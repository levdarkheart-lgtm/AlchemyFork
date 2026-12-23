-- Measure union coverage between two instants. Preserve signed original differences separately.
create macro coverage(t,covered,finish) as coalesce(covered-greatest(0,finish-t),0);
create table windows as
select command_id,marker,stamp from (
    select command_id,commit_begin_ns,native_commit_end_ns,gpu_start_ns from lifecycle where gpu_time_valid
) unpivot(stamp for marker in (commit_begin_ns,native_commit_end_ns,gpu_start_ns));

create table coverage_points as
select w.*,coverage(stamp,g.cumulative_ns,g.end_ns) as observed_ns
from windows w asof left join gpu_union g on w.stamp>=g.start_ns;

create table command_basics as
with totals as (
  select command_id,
    max(observed_ns) filter (marker='commit_begin_ns') as at_entry,
    max(observed_ns) filter (marker='native_commit_end_ns') as at_return,
    max(observed_ns) filter (marker='gpu_start_ns') as at_start
  from coverage_points group by command_id
), detailed as (
  select l.*,rs.* exclude(command_id),
    case when entry_to_gpu_ns>=0 then at_start-at_entry end as covered_since_entry_ns,
    case when native_return_to_gpu_ns>=0 then at_start-at_return end as covered_since_return_ns,
    entry_to_gpu_ns-covered_since_entry_ns as uncovered_since_entry_ns,
    native_return_to_gpu_ns-covered_since_return_ns as uncovered_since_return_ns,
    lag(l.command_id) over q as predecessor_id,
    lag(l.gpu_end_ns) over q as predecessor_end_ns,
    lag(l.native_commit_end_ns) over q as predecessor_return_ns,
    row_number() over q-1 as preceding_commits,
    case when next_interval_ns>60000000 then 'over60' when next_interval_ns<=40000000 then 'at_most40'
         when next_interval_ns>40000000 then '40_to_60' end as delivery_group,
    case when entry_to_gpu_ns>60000000 then 'over60' when entry_to_gpu_ns>20000000 then '20_to_60'
         when entry_to_gpu_ns<=20000000 then 'at_most20' end as latency_group
  from lifecycle l left join totals using(command_id) left join resource_summary rs using(command_id)
  window q as (partition by l.queue_id order by l.queue_submission_index,l.commit_begin_ns,l.command_id)
)
select *,gpu_start_ns-predecessor_end_ns as since_predecessor_ns,
     predecessor_end_ns>commit_begin_ns as predecessor_pending
from detailed;

create table gaps as
select g.island as gap_id,g.end_ns as start_ns,g.next_start_ns as end_ns,g.next_start_ns-g.end_ns as gap_ns,
       g.last_id as preceding_command_id,g.next_id as following_command_id,
       p.frame_id as preceding_frame,p.label as preceding_label,n.frame_id as following_frame,n.label as following_label,
       n.commit_begin_ns,n.native_commit_begin_ns,n.native_commit_end_ns,n.scheduled_callback_received_ns,
       n.entry_to_gpu_ns,n.origin_phase,n.probe_kind,n.probe_id,n.face,n.radiance,
       n.native_commit_end_ns<=g.end_ns as following_returned_by_start,
       case when n.native_commit_end_ns>0 then greatest(0,g.next_start_ns-greatest(g.end_ns,n.native_commit_end_ns)) end as after_following_return_ns,
       case when n.native_commit_end_ns<=g.end_ns then 'following already returned'
            when n.native_commit_begin_ns<=g.end_ns then 'following inside commit'
            when n.native_commit_begin_ns>g.end_ns then 'following not yet committed'
            else 'no native timing' end as following_command_at_start
from gpu_union g join lifecycle p on p.command_id=g.last_id join lifecycle n on n.command_id=g.next_id;

create table view_clocks as
select frame_id,view_kind,
    min(commit_begin_ns) as first_commit_ns,max(commit_end_ns) as last_return_ns,
    min(gpu_start_ns) as first_gpu_start_ns,max(gpu_end_ns) as last_gpu_end_ns,
    arg_max(command_id,entry_to_gpu_ns) as most_delayed_id,
    max(entry_to_gpu_ns) as max_entry_ns,max(native_return_to_gpu_ns) as max_post_return_ns,
    max(native_commit_ns) as max_native_ns,sum(native_commit_ns) as summed_native_ns,
    max(uncovered_since_entry_ns) as max_uncovered_ns,max(uncovered_since_return_ns) as max_post_uncovered_ns,
    min(commit_begin_ns) filter(contains(label,'G-buffer bootstrap')) as gbuffer_entry_ns,
    min(gpu_start_ns) filter(contains(label,'G-buffer bootstrap')) as gbuffer_gpu_ns,
    count(*) as commands,count(gpu_start_ns) as gpu_times,count(native_commit_begin_ns) as native_pairs,
    sum(total_distinct) as registered_resources,sum(read_count) as reads,sum(write_count) as writes,
    sum(pending_writers) as sampled_pending_writers
from command_basics where frame_id>0 and commit_begin_ns is not null group by frame_id,view_kind;

create table ui as
select f.frame_id,c.command_id as ui_id,c.commit_begin_ns as ui_entry_ns,c.native_commit_end_ns as ui_return_ns,
    c.gpu_start_ns as ui_gpu_start_ns,c.gpu_end_ns as ui_gpu_end_ns,f.actual_ns-c.gpu_end_ns as after_ui_ns,
    c.gpu_end_ns-lag(c.gpu_end_ns) over(order by f.frame_id) as ui_end_interval_ns
from frames f left join lifecycle c on c.command_id=f.ui_command_id;

create table combined as
select f.*,u.* exclude(frame_id),v.* exclude(frame_id,view_kind),
     v.first_commit_ns-u.ui_entry_ns as ui_to_probe_entry_ns,v.gbuffer_gpu_ns-u.ui_gpu_end_ns as ui_end_to_gbuffer_ns,
     m.first_commit_ns as next_main_commit_ns,m.first_gpu_start_ns as next_main_gpu_start_ns,
     m.first_commit_ns-u.ui_entry_ns as ui_to_next_main_ns,
     m.first_commit_ns-f.manager_end_ns as after_manager_to_main_ns,
     m.first_gpu_start_ns-m.first_commit_ns as main_first_delay_ns,
     i.ui_entry_ns as next_ui_entry_ns,i.ui_gpu_end_ns as next_ui_gpu_end_ns,
     i.ui_end_interval_ns as next_ui_end_interval_ns,i.after_ui_ns as next_after_ui_ns,
     case when f.transaction_id>0 then f.frame_id-min(f.frame_id) over(partition by f.transaction_id) end as tx_age_frames,
     case when f.phase in ('L1','L2') then 'light' when f.phase in ('D1','D2') then 'detail'
          when f.phase='B' then 'frozen' else 'other' end as exposure,
     case when f.started and f.probe_kind='scene' then concat(if(f.radiance=1,'R','I'),f.face)
          when f.started then f.probe_kind when not f.started then 'none' end as cohort
from frames f join ui u using(frame_id)
left join view_clocks v on v.frame_id=f.frame_id and v.view_kind=3
left join view_clocks m on m.frame_id=f.frame_id+1 and m.view_kind=1
left join ui i on i.frame_id=f.frame_id+1;

create table cases as
with triggers as (
   select 'C'||command_id as case_id,'command' as reason,frame_id,command_id,
          least(commit_begin_ns,native_commit_begin_ns) as start_ns,gpu_start_ns as end_ns,
          origin_phase as phase,longest_delay_ns as duration_ns
   from command_basics where longest_delay_ns>60000000
   union all
   select 'P'||callback_sequence,'presentation',frame_id,command_id,actual_ns-interval_ns,actual_ns,display_phase,interval_ns
   from presentations where interval_ns>60000000
   union all
   select 'F'||frame_id,'viewer iteration',frame_id,null,start_mach_ns,end_mach_ns,phase,end_mach_ns-start_mach_ns
   from frames where end_mach_ns-start_mach_ns>60000000
), linked as (
   select t.*,coalesce(nullif(t.frame_id,0),x.frame_id) as context_frame from triggers t
   asof left join frames x on t.start_ns>=x.start_mach_ns
)
select t.*,greatest(0,t.context_frame-5) as first_frame,t.context_frame+5 as last_frame,
      least(start_ns-250000000,a.start_mach_ns) as from_ns,greatest(end_ns+250000000,b.end_mach_ns) as through_ns,
      a.frame_id is null or b.frame_id is null as missing_edge_frames
from linked t left join frames a on a.frame_id=t.context_frame-5 left join frames b on b.frame_id=t.context_frame+5;

-- One consolidated event table. Link each case by frame range OR absolute clock intersection.
create table event_index as
select sequence,mach_ns,event,name,frame_id,view_kind,view_index,command_id,iteration_id
from events where sequence is not null;

create table transactions as
select transaction_id,probe_id,probe_kind,min(frame_id) as first_frame,max(frame_id) as last_frame,
    min(face_start_ns) as start_ns,max(face_end_ns) as end_ns,count(*) as attempts,countif(succeeded) as successes,
    count(distinct face+6*radiance) filter(succeeded) as distinct_succeeded,
    bool_or(new_transaction) as start_seen,bool_or(finished) as finish_seen,
    sum(face_cpu_ns) as total_face_cpu_ns,sum(geometry_cpu_ns) as total_geometry_ns,
    sum(lighting_cpu_ns) as total_lighting_ns,max(manager_wall_ns) as max_manager_ns,
    max(max_entry_ns) as max_delay_ns,max(next_interval_ns) as max_delivery_ns,
    arg_min(phase,frame_id) as first_phase,count(distinct phase) as phase_count
from combined where transaction_id>0 group by transaction_id,probe_id,probe_kind;

create table matches as
with candidates as (
   select c.command_id as delayed_id,b.command_id as reference_id,c.frame_id as delayed_frame,b.frame_id as reference_frame,
          c.origin_phase,c.view_kind,c.label,c.probe_kind,c.probe_id,c.face,c.radiance,
          c.entry_to_gpu_ns as delayed_ns,b.entry_to_gpu_ns as reference_ns,
          c.native_commit_ns as delayed_native_ns,b.native_commit_ns as reference_native_ns,
          c.uncovered_since_entry_ns as delayed_uncovered_ns,b.uncovered_since_entry_ns as reference_uncovered_ns,
          c.next_interval_ns as delayed_display_ns,b.next_interval_ns as reference_display_ns,
          c.probe_id=b.probe_id as same_probe,c.origin_phase=b.origin_phase as same_phase,
          f.camera_hash=g.camera_hash as same_camera,
          abs(f.visible_avatars::bigint-g.visible_avatars::bigint) as avatar_delta,
          abs(c.fx_inflight_before::bigint-b.fx_inflight_before::bigint) as inflight_delta,
          abs(f.frame_id-g.frame_id) as frame_delta,
          f.manager_cpu_ns as delayed_manager_cpu_ns,g.manager_cpu_ns as reference_manager_cpu_ns
   from command_basics c join command_basics b on c.view_kind=b.view_kind and c.label=b.label
        and b.probe_kind is not distinct from c.probe_kind and b.face is not distinct from c.face
        and b.radiance is not distinct from c.radiance and b.tier is not distinct from c.tier
   join frames f on f.frame_id=c.frame_id join frames g on g.frame_id=b.frame_id
   where c.longest_delay_ns>60000000 and b.entry_to_gpu_ns between 0 and 20000000
     and c.frame_id<>b.frame_id
)
select choice.* from (
    select arg_min(c,row(if(same_probe,0,1),if(same_phase,0,1),if(same_camera,0,1),
          avatar_delta,inflight_delta,frame_delta,reference_id)) as choice
    from candidates c group by delayed_id);

-- Observed allocation and pipeline creation starts inside each create-to-GPU-start window.
-- A single event can overlap several commands and its caller may be unrelated.
create table activity as
with marks as (
   select start_ns,1 as allocations,0 as pipelines from fx_allocation
   union all select start_ns,0,1 from fx_pipeline
), totals as (
   select start_ns,sum(allocations) over(order by start_ns) as allocations,sum(pipelines) over(order by start_ns) as pipelines
   from marks
)
select l.command_id,
    coalesce(b.allocations,0)-coalesce(a.allocations,0) as allocation_events,
    coalesce(b.pipelines,0)-coalesce(a.pipelines,0) as pipeline_events
from lifecycle l asof left join totals a on a.start_ns<l.create_begin_ns
asof left join totals b on b.start_ns<l.gpu_start_ns
where l.create_begin_ns is not null and l.gpu_start_ns>=l.create_begin_ns;

create table probe_pairs as
select i.phase,i.probe_id,i.transaction_id,i.face,i.frame_id as id_i,r.frame_id as id_r,
       i.manager_cpu_ns as manager_i_ns,r.manager_cpu_ns as manager_r_ns,
       i.geometry_cpu_ns as geometry_i_ns,r.geometry_cpu_ns as geometry_r_ns,
       i.lighting_cpu_ns as lighting_i_ns,r.lighting_cpu_ns as lighting_r_ns,
       i.face_cpu_ns as face_i_ns,r.face_cpu_ns as face_r_ns,
       i.max_entry_ns as delay_i_ns,r.max_entry_ns as delay_r_ns,
       i.next_interval_ns as display_i_ns,r.next_interval_ns as display_r_ns,
       i.camera_hash=r.camera_hash as same_camera,
       i.visible_avatars=r.visible_avatars as same_visible_avatars,
       i.scheduler_peak=r.scheduler_peak as same_scheduler_peak,
       i.probe_visible_list=r.probe_visible_list as same_visibility_count,
       i.probe_points=r.probe_points as same_light_count,
       i.upload_bytes as uploaded_i,r.upload_bytes as uploaded_r
from combined i join combined r using(phase,probe_id,transaction_id,face)
where i.transaction_id>0 and i.succeeded and r.succeeded and i.radiance=0 and r.radiance=1
      and i.probe_kind='scene' and r.probe_kind='scene' and i.attempts=1 and r.attempts=1;
