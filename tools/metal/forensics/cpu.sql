create table counters as
select sequence,frame_id,view_kind,view_index,mach_ns,name,v0::bigint as scope_id,v1,v2,v3,v4,v5,v6,v7
from metrics where starts_with(name,'cnt2_');

create table observed_scopes as
with timed as (
  select sequence,frame_id,view_kind,view_index,mach_ns,name,v0::bigint as scope_id,v1::bigint as parent_id,
  v2 as thread_id,v3 as source_line,v4::bigint as wall_begin_ns,v5::bigint as wall_end_ns,
  v6::bigint as thread_cpu_begin_ns,v7::bigint as thread_cpu_end_ns,
  elapsed(v4,v5) as inclusive_wall_ns,elapsed(v6,v7) as inclusive_cpu_ns
  from metrics where starts_with(name,'cpu2_') and name<>'cpu2_command'
)
select *,count(*) over(partition by scope_id) as id_rows,
  lag(wall_end_ns) over(partition by parent_id,thread_id order by wall_begin_ns,sequence)>wall_begin_ns as overlapping_sibling
from timed;

create table scopes as
with children as (
  select parent_id,thread_id,sum(inclusive_wall_ns) as child_wall_ns,sum(inclusive_cpu_ns) as child_cpu_ns,
         count(*) as child_count,count(inclusive_cpu_ns) as cpu_valid_children,
         min(wall_begin_ns) as first_child_ns,max(wall_end_ns) as last_child_ns,bool_or(overlapping_sibling) as overlapping
  from observed_scopes where parent_id>0 group by parent_id,thread_id
), roots as (
  select scope_id,thread_id,wall_begin_ns,wall_end_ns,frame_id,name
  from observed_scopes where name in ('cpu2_geometry','cpu2_lighting')
), command_links as (
  select scope_id,count(*) as links,min(command_id) as one_command_id from cpu2_command group by scope_id
), linked as (
  select s.scope_id,s.frame_id,s.thread_id,s.wall_begin_ns,s.wall_end_ns,c.links,c.one_command_id
  from observed_scopes s join command_links c using(scope_id)
), closest as (
  select s.scope_id,l.scope_id as command_scope_id,l.links,l.one_command_id
  from observed_scopes s join linked l on l.frame_id=s.frame_id and l.thread_id=s.thread_id
   and l.wall_begin_ns<=s.wall_begin_ns and s.wall_end_ns<=l.wall_end_ns
  qualify row_number() over(partition by s.scope_id order by l.wall_begin_ns desc,l.scope_id desc)=1
), costs as (
  select s.*,coalesce(ch.child_count,0) as direct_children,
    (ch.child_count is null or (ch.first_child_ns>=s.wall_begin_ns and ch.last_child_ns<=s.wall_end_ns and not coalesce(ch.overlapping,false)))
      and s.id_rows=1 as valid_children,
    case when valid_children then inclusive_wall_ns-coalesce(child_wall_ns,0) end as exclusive_wall_ns,
    case when valid_children and (ch.child_count is null or ch.cpu_valid_children=ch.child_count)
      then inclusive_cpu_ns-coalesce(child_cpu_ns,0) end as exclusive_cpu_ns
  from observed_scopes s left join children ch on s.scope_id=ch.parent_id and s.thread_id=ch.thread_id
)
select s.*,loc.source_file,loc.source_function,loc.category,cm.command_scope_id,cm.links,case when cm.links=1 then cm.one_command_id end as command_id,
       r.name as parent_stage,r.scope_id as stage_id,f.phase,f.probe_kind as frame_probe_kind,
       if(s.view_kind=3 and f.attempts=1,f.transaction_id,null) as transaction_id,if(s.view_kind=3 and f.attempts=1,f.probe_id,null) as probe_id,
       if(s.view_kind=3 and f.attempts=1,f.face,null) as face,if(s.view_kind=3 and f.attempts=1,f.radiance,null) as radiance,
       s.thread_id=(select mode(thread_id) from observed_scopes where name='cpu2_manager') as on_manager_thread
from costs s left join locations loc using(name)
left join closest cm using(scope_id)
left join roots r on r.frame_id=s.frame_id and r.thread_id=s.thread_id and r.wall_begin_ns<=s.wall_begin_ns and r.wall_end_ns>=s.wall_end_ns
left join frames f on f.frame_id=s.frame_id;

create table detailed_costs as
select frame_id,view_kind,sum(inclusive_cpu_ns) filter(name='cpu2_geometry') as detail_geometry_ns,
    sum(inclusive_cpu_ns) filter(name='cpu2_lighting') as detail_lighting_ns,
    sum(inclusive_cpu_ns) filter(name='cpu2_manager') as detail_manager_ns,
    sum(inclusive_cpu_ns) filter(name='cpu2_face') as detail_face_ns,
    sum(exclusive_cpu_ns) filter(parent_stage='cpu2_geometry' and scope_id<>stage_id) as geometry_children_ns,
    sum(exclusive_cpu_ns) filter(parent_stage='cpu2_lighting' and scope_id<>stage_id) as lighting_children_ns,
    sum(exclusive_cpu_ns) filter(name='cpu2_geometry') as geometry_residual_ns,
    sum(exclusive_cpu_ns) filter(name='cpu2_lighting') as lighting_residual_ns,
    sum(exclusive_cpu_ns) filter(on_manager_thread) as measured_thread_ns,
    sum(exclusive_cpu_ns) filter(not on_manager_thread) as other_thread_ns,
    count(*) as scopes,countif(exclusive_cpu_ns is null or exclusive_cpu_ns<0) as suspect_exclusive
from scopes group by frame_id,view_kind;

create table cpu_comparisons as
with dimensions as (
  select f.frame_id,f.phase,f.exposure,f.next_interval_ns,f.max_entry_ns,f.started,f.probe_kind,
    f.probe_id,f.face,f.radiance,f.transaction_id,f.cohort,f.face_cpu_ns,f.manager_cpu_ns,
    v.view_kind,
    case when v.view_kind=1 then 'main' when v.view_kind=2 then 'hero' else 'ordinary' end as owner,
    case when v.view_kind=1 then if(f.started,'main with capture','main without known capture')
         when v.view_kind=2 then 'hero' else f.cohort end as comparison,
    case when f.next_interval_ns>60000000 then 'display_over60'
         when f.next_interval_ns<=40000000 then 'display_at_most40'
         when f.next_interval_ns is not null then 'display_40_to_60' else 'unpaired' end as delivery_group,
    case when f.max_entry_ns>60000000 then 'probe_delay_over60'
         when f.max_entry_ns<=20000000 then 'probe_delay_at_most20'
         when f.max_entry_ns is not null then 'probe_delay_20_to_60' else 'unpaired' end as delay_group
  from combined f join detailed_costs v using(frame_id)
)
select d.*,c.* exclude(frame_id,view_kind),k.* exclude(frame_id,view_kind),
    c.detail_geometry_ns+c.detail_lighting_ns as encoding_cpu_ns,
    v.registered_resources,v.commands,v.max_native_ns as view_max_native_ns,
    c.geometry_children_ns/nullif(c.detail_geometry_ns,0) as geometry_decomposed,
    c.lighting_children_ns/nullif(c.detail_lighting_ns,0) as lighting_decomposed,
    c.detail_geometry_ns/nullif(k.gdraw_indexed_draws,0) as geometry_ns_per_indexed_draw,
    c.detail_geometry_ns/nullif(k.gdraw_indexed_triangles,0) as geometry_ns_per_triangle,
    c.detail_geometry_ns/nullif(k.sort_accepted_drawables,0) as geometry_ns_per_drawable,
    c.detail_geometry_ns/nullif(k.gdraw_material_owner_count,0) as geometry_ns_per_material_owner,
    c.detail_lighting_ns/nullif(coalesce(k.local_light_count,0)+coalesce(k.projector_light_count,0),0) as lighting_ns_per_light,
    encoding_cpu_ns/nullif(v.registered_resources,0) as encoding_ns_per_registration
from dimensions d join detailed_costs c using(frame_id,view_kind)
left join operation_counts k using(frame_id,view_kind)
left join view_clocks v using(frame_id,view_kind);

create table hotspot_samples as
with per_frame as (
    select frame_id,view_kind,name,source_line,source_file,source_function,category,parent_stage,on_manager_thread,
       count(*) as calls,count(exclusive_cpu_ns) as timed_calls,
       sum(inclusive_cpu_ns)/1e6 as inclusive_cpu_ms,sum(inclusive_wall_ns)/1e6 as inclusive_wall_ms,
       sum(exclusive_cpu_ns)/1e6 as exclusive_cpu_ms,sum(exclusive_wall_ns)/1e6 as exclusive_wall_ms
    from scopes group by all
)
select p.*,c.comparison,c.owner,c.delivery_group,c.delay_group,c.cohort,c.phase,c.probe_kind,c.started,c.radiance,c.face,
       c.detail_geometry_ns,c.detail_lighting_ns,c.detail_manager_ns,c.manager_cpu_ns
from per_frame p join cpu_comparisons c using(frame_id,view_kind);

create table cpu_groups as
with expanded as (
    select h.*,unnest(['all',comparison,delivery_group,delay_group,owner||'_'||phase,
     case when owner='ordinary' and probe_kind='scene' then cohort||'_'||delivery_group end]) as population
    from hotspot_samples h
)
select * from expanded where population is not null;

create table denominators as
select owner,population,count(*) as views,sum(detail_geometry_ns)/1e6 as geometry_total_ms,
       sum(detail_lighting_ns)/1e6 as lighting_total_ms,sum(manager_cpu_ns)/1e6 as manager_total_ms
from (select distinct owner,population,frame_id,detail_geometry_ns,detail_lighting_ns,manager_cpu_ns from cpu_groups)
group by owner,population;

create table hotspots as
with samples as (
  select owner,population,on_manager_thread,name,source_line,source_file,source_function,category,parent_stage,
     sum(calls) as call_count,sum(timed_calls) as valid_exclusive_calls,count(*) as views_with_scope,
     sum(inclusive_cpu_ms) as total_cpu_ms,sum(inclusive_wall_ms) as total_wall_ms,
     sum(exclusive_cpu_ms) as exclusive_cpu_ms,sum(exclusive_wall_ms) as exclusive_wall_ms,
     avg(exclusive_cpu_ms) as mean_per_observed_view_ms,median(exclusive_cpu_ms) as median_per_observed_view_ms,
     quantile_cont(exclusive_cpu_ms,.95) as p95_per_observed_view_ms,quantile_cont(exclusive_cpu_ms,.99) as p99_per_observed_view_ms,
     max(exclusive_cpu_ms) as max_per_observed_view_ms
  from cpu_groups group by all
)
select a.*,b.views,case when a.owner='ordinary' and on_manager_thread then 100*exclusive_cpu_ms/nullif(b.manager_total_ms,0) end as percent_probe,
  case when parent_stage='cpu2_geometry' then 100*exclusive_cpu_ms/nullif(b.geometry_total_ms,0) end as percent_geometry,
  case when parent_stage='cpu2_lighting' then 100*exclusive_cpu_ms/nullif(b.lighting_total_ms,0) end as percent_lighting,
  row_number() over(partition by owner,population order by round(exclusive_cpu_ms * 1e6) desc,name,source_line,parent_stage,on_manager_thread) as cost_rank
from samples a join denominators b using(owner,population);

-- Fingerprints describe only inputs covered by their producer. Match the same operation ordinal.
create table repeated_inputs as
with fingerprints as (
  select c.frame_id,s.name as operation,c.name as counter,s.source_line,f.transaction_id,f.probe_id,f.face,f.radiance,
     row_number() over(partition by c.frame_id,s.name,c.name,s.source_line order by s.wall_begin_ns,c.sequence) as occurrence,
     c.v1,c.v2,c.v3,c.v4,c.v5,c.v6,c.v7,b.v1 as visited_rows
  from counters c join scopes s using(scope_id)
  join frames f on c.frame_id=f.frame_id
  left join (select scope_id,v1 from counters where name='cnt2_batch') b on b.scope_id=c.scope_id
  where c.name in ('cnt2_signature','cnt2_local','cnt2_projector_sig','cnt2_points','cnt2_projectors')
      and c.view_kind=3 and f.started and f.transaction_id>0
)
select a.*,b.frame_id as radiance_frame,b.visited_rows as radiance_rows,b.v6 as radiance_v6,b.v7 as radiance_v7,
  case when a.counter='cnt2_signature' and a.visited_rows=b.visited_rows and a.visited_rows>0 and a.v6>0 and a.v6=b.v6 then a.v1=b.v1 end as same_geometry,
  case when a.counter='cnt2_signature' and a.visited_rows=b.visited_rows and a.visited_rows>0 then a.v2=b.v2 end as same_material,
  case when a.counter='cnt2_signature' and a.visited_rows=b.visited_rows and a.visited_rows>0 and a.v7>0 and a.v7=b.v7 then a.v3=b.v3 end as same_texture0,
  case when a.counter='cnt2_signature' and a.visited_rows=b.visited_rows and a.visited_rows>0 then a.v4=b.v4 end as same_view,
  case when a.counter='cnt2_projector_sig' then a.v1=b.v1
       when a.counter in ('cnt2_points','cnt2_projectors','cnt2_local') then a.v7=b.v7 end as same_lights
from fingerprints a join fingerprints b using(transaction_id,probe_id,face,operation,counter,source_line,occurrence)
where a.radiance=0 and b.radiance=1;
