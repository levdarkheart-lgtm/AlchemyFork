create table phases as
with origins as (
  select distinct phase_code,phase_start_ns as start_ns from aba_phase
  union select phase_code,phase_start_ns from aba_transition
), timeline as (
  select *, lead(start_ns) over(order by start_ns) as next_ns from origins join phase_labels using (phase_code)
)
select *, (end_ns-start_ns)/1e9 as duration_s from (select phase_code,phase,start_ns,coalesce(next_ns,(select max(mach_ns) from events)) as end_ns,
       next_ns is not null as observed_end from timeline);

create table iterations as
select e.iteration_id,e.begin_display_frame,e.end_display_frame,e.start_mach_ns,e.end_mach_ns,
       e.outcome,e.native_exact,e.begin_flags,e.end_flags,e.drawable_width,e.drawable_height,e.quality,
       e.begin_teleport_state,e.end_teleport_state,e.begin_startup_state,e.end_startup_state,
       ph.phase,ph.phase_code,a.phase_flags,a.stable_ready_frames,a.ordinary_outstanding,
       a.display_id as phase_frame,ph.start_ns as phase_start_ns
from (select * from events where event='frame') e
left join aba_phase a using(iteration_id)
asof left join phases ph on ph.start_ns<=e.start_mach_ns;

-- Only unique layer + drawable pairs are safe to associate. ID zero is valid.
create table presentations as
with submit as (
  select *,count(*) over(partition by layer_id,drawable_id) as registrations from pacing_present
), callbacks as (
  select *,count(*) over(partition by layer_id,drawable_id) as callbacks from pacing_presented
), delivered as (
  select coalesce(s.layer_id,c.layer_id) as layer_id,coalesce(s.drawable_id,c.drawable_id) as drawable_id,
      s.tag_frame as frame_id,s.sequence,s.command_id,s.submit_ns,s.submit_end_ns,s.generation,s.schedule_mode,
      c.sequence as callback_sequence,c.callback_ns,c.presented_bits,s.registrations,c.callbacks,
      seconds_ns(c.presented_bits) as actual_ns,
      case when c.callback_ns is null then 'unpaired_registration'
           when c.presented_bits=0 then 'zero'
           when actual_ns is null then 'invalid'
           when s.command_id is null then 'unpaired_positive' else 'positive' end as status
  from submit s full join callbacks c on s.layer_id=c.layer_id and s.drawable_id=c.drawable_id
      and s.registrations=1 and c.callbacks=1
), observed as (
  select d.*, p.phase as display_phase from delivered d asof left join phases p on d.actual_ns>=p.start_ns
)
select *,actual_ns-lag(actual_ns) over w as interval_ns,
    display_phase=lag(display_phase) over w as within_phase,
    lag(frame_id) over w as prior_delivery_frame,callback_ns-actual_ns as callback_delay_ns,
    actual_ns is not null and count(*) over (partition by actual_ns)>1 as duplicate_time
from observed window w as (order by actual_ns nulls last,callback_sequence,sequence);

create table frames as
with logical as (
  select end_display_frame as frame_id,* from iterations where end_display_frame>begin_display_frame
), packs as (
  select tag_frame,max(sampled_count) as samples,count(*) as pack_count,
      countif(has_sh=1 and has_radiance=1 and sampled_count>0) as packs_bound
  from aba_probe_pack group by tag_frame
), telemetry as (
  select frame_id,max(v1::bigint-v0::bigint) filter(name='cpu_world_encoding' and view_kind=3) as geometry_wall_ns,
      max(v1::bigint-v0::bigint) filter(name='cpu_lighting_encoding' and view_kind=3) as lighting_wall_ns,
      max(nullif(v2,0)) filter(name='cpu_world_encoding' and view_kind=3) as geometry_cpu_ns,
      max(nullif(v2,0)) filter(name='cpu_lighting_encoding' and view_kind=3) as lighting_cpu_ns,
      max(v2) filter(name='aba_queue') as scheduler_peak,
      max(v0) filter(name='aba_cull' and view_kind=3) as probe_visible_list,
      max(v0) filter(name='aba_cull' and view_kind=1) as main_visible_list,
      max(v0) filter(name='local_light_workload' and view_kind=3) as probe_points,
      max(v0) filter(name='projector_workload' and view_kind=3) as probe_projectors
  from metrics where name in ('cpu_world_encoding','cpu_lighting_encoding','aba_queue','aba_cull','local_light_workload','projector_workload')
  group by frame_id
), face as (
  select tag_frame,transaction_id,probe_id,face,radiance,face_flags,cube,face_start_ns,face_end_ns,
      (face_flags & 1)>0 as default_probe,(face_flags & 4)>0 as is_dynamic,
      (face_flags & 64)>0 as started,(face_flags & 128)>0 as succeeded,
      (face_flags & 256)>0 as new_transaction,(face_flags & 512)>0 as finished,
      count(*) over(partition by tag_frame) as attempts
  from aba_probe_face qualify row_number() over(partition by tag_frame order by sequence)=1
), combined as (
  select f.*,fa.* exclude(tag_frame,started),case when fa.attempts=1 then fa.started
           when fa.attempts is null and sel.decision not in (2,3,4) then false end as started,
       case when fa.attempts>1 then 'ambiguous' when fa.default_probe then 'default'
            when not fa.default_probe then 'scene' when sel.decision not in (2,3,4) then 'none' else 'unknown' end as probe_kind,
       a.manager_start_ns,a.manager_end_ns,a.manager_end_ns-a.manager_start_ns as manager_wall_ns,
       elapsed(mc.manager_cpu_begin_ns,mc.manager_cpu_end_ns) as manager_cpu_ns,
       elapsed(fc.face_cpu_begin_ns,fc.face_cpu_end_ns) as face_cpu_ns,
       a.before_flags,a.after_flags,a.probe_count,a.allocated,a.relevant,
       sel.decision,sel.reason,sel.pending_age,sel.default_age_ns,
       p.* exclude(tag_frame),t.* exclude(frame_id),d.resolution,d.world_begin_ns,d.world_end_ns,d.native_sequence,
       c.camera_hash,c.region_change,c.drawable_w,c.drawable_h,c.scene_w,c.scene_h,c.avatars,c.visible_avatars,
       l.uploads,l.upload_bytes,l.pressure_requests,l.queued_requests,l.optional_views_in_flight,
       b.main_busy,b.required_main_pressure_ns,b.required_main_cpu_ns,
       m.effective_mode_reported,m.mode_known,m.interpolation_enabled,m.vsync,m.edr,
       r.assigned,r.fading,r.incomplete,r.unpublished_pairs,r.main_visible,r.default_ready,
       v.command_id as ui_command_id,v.actual_ns,v.display_phase,v.interval_ns,v.within_phase,v.prior_delivery_frame
  from logical f
  left join face fa on fa.tag_frame=f.frame_id
  left join aba_probe a on a.tag_frame=f.frame_id
  left join aba_probe_cpu mc on mc.tag_frame=f.frame_id
  left join aba_probe_face_cpu fc on fc.tag_frame=f.frame_id and fc.transaction_id=fa.transaction_id
  left join aba_probe_detail d on d.tag_frame=f.frame_id and d.transaction_id=fa.transaction_id
  left join aba_probe_select sel on sel.tag_frame=f.frame_id
  left join packs p on p.tag_frame=f.frame_id
  left join telemetry t on t.frame_id=f.frame_id
  left join aba_camera c on c.tag_frame=f.frame_id
  left join aba_load l on l.tag_frame=f.frame_id
  left join aba_mode m on m.tag_frame=f.frame_id
  left join aba_ready r on r.tag_frame=f.frame_id
  left join aba_budget b on b.tag_frame=f.frame_id
  left join (select * from presentations where actual_ns>0 qualify count(*) over(partition by frame_id)=1) v
       on v.frame_id=f.frame_id
)
select *,case when lead(frame_id) over w = frame_id+1 and lead(phase) over w=phase
    and lead(display_phase) over w=phase and lead(within_phase) over w and lead(prior_delivery_frame) over w=frame_id
    then lead(interval_ns) over w end as next_interval_ns
from combined window w as (order by frame_id);

create table waits as
with pending as (
 select sequence,caller_frame_id as frame_id,caller_view_kind as view_kind,command_id,
   event,mach_ns as end_ns,native_status,
   case when lag(event) over w='command_wait_begin' then lag(mach_ns) over w end as start_ns
 from events where event in ('command_wait_begin','command_wait_end')
 window w as (partition by command_id,caller_frame_id,caller_view_kind,caller_view_index order by sequence)
), spans as (
 select sequence,frame_id,view_kind,command_id,'command' as name,start_ns,end_ns,native_status from pending where event='command_wait_end'
 union all
 select sequence,frame_id,view_kind,null,name,v0,v1,null from metrics where name in
      ('pacing_slot','aba_fence','aba_reuse','pacing_fence_wait','cpu_shadow_encoding_join')
 union all select sequence,tag_frame,view_kind,null,'drawable',start_ns,end_ns,null from pacing_drawable
 union all select sequence,tag_frame,view_kind,null,'previous_main_group',start_ns,start_ns+wall_ns,null from pacing_main_wait
 union all select sequence,tag_frame,view_kind,command_id,'queue_mutex',queue_mutex_start_ns,queue_mutex_end_ns,null from pacing_command
 union all select sequence,tag_frame,view_kind,command_id,'scheduler_mutex',mutex_start_ns,mutex_end_ns,null from pacing_submit
)
select *,elapsed(start_ns,end_ns) as duration_ns from spans;
