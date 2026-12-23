-- Keep timestamps from each producer separate. No ordering assumptions on producer arrival.
create table wrapper as
select command_id,min(frame_id) as frame_id,min(view_kind) as view_kind,min(view_index) as view_index,
       min(label) as label,bool_or(created) as created,
       min(mach_ns) filter (event='command_create_begin') as create_begin_ns,
       min(mach_ns) filter (event='command_create_end') as create_end_ns,
       min(mach_ns) filter (event='command_commit_begin') as commit_begin_ns,
       min(mach_ns) filter (event='command_commit_end') as commit_end_ns,
       min(mach_ns) filter (event='command_abandon') as abandon_ns,
       min(mach_ns) filter (event='command_complete') as complete_ns,
       min(callback_received_ns) as callback_received_ns,min(native_status) as native_status,
       min(native_error_code) as native_error_code,bool_or(gpu_time_valid) as gpu_time_valid,
       min(gpu_start_bits) as gpu_start_bits,min(gpu_end_bits) as gpu_end_bits,
       round(min(gpu_start_seconds) filter (gpu_time_valid)*1e9)::bigint as gpu_start_ns,
       round(min(gpu_end_seconds) filter (gpu_time_valid)*1e9)::bigint as gpu_end_ns,
       count(*)-count(distinct event) as duplicates,count(distinct frame_id) as tags
from events where starts_with(event,'command_') and event not in ('command_wait_begin','command_wait_end')
group by command_id;

create table lifecycle as
with retirement as (
  select command_id,min(retirement_begin_ns) as retirement_begin_ns,
      max(retirement_end_ns) as retirement_end_ns,count(*) as retirements
  from fx_retire group by command_id
), batches as (
  select 'main' as batch_owner,* from pacing_main_batch
  union all select 'shadow' as batch_owner,* from pacing_shadow_batch
), timing as (
  select w.*,a.outer_start_ns,a.native_commit_begin_ns,a.native_commit_end_ns,a.outer_end_ns,
      a.submit_cpu_begin_ns,a.submit_cpu_end_ns,a.signpost_host_ns,
      t.* exclude(command_id,tag_frame,sequence,mach_ns,view_index,view_kind),
      c.* exclude(command_id,tag_frame,sequence,mach_ns,view_index,view_kind),
      e.first_encoder_begin_ns,e.last_encoder_end_ns,e.passes_begun,e.passes_ended,
      coalesce(e.resource_serial,q.resource_serial) as resource_serial,
      coalesce(e.queue_id,q.queue_id,r.queue_id) as queue_id,e.queue_submission_index,
      s.scheduled_callback_received_ns,s.scheduled_callback_thread_id,s.scheduled_status,
      d.completed_callback_received_ns,d.completion_callback_thread_id,d.completion_status,
      d.kernel_start_bits,d.kernel_end_bits,seconds_ns(d.kernel_start_bits) as kernel_start_ns,
      seconds_ns(d.kernel_end_bits) as kernel_end_ns,d.error_code_bits,d.outstanding_after,
      b.batch_owner,b.group_id,b.ticket,b.pending_groups,b.pending_commands,
      b.admission_start_ns,b.admission_end_ns,
      p.submission_serial,p.begin_serial,p.slot,p.in_flight_before,p.mutex_start_ns,p.mutex_end_ns,
      q.queue_mutex_start_ns,q.queue_mutex_end_ns,q.resource_pass_mask,
      r.total_distinct,r.read_count,r.write_count,r.pass_count,r.opaque,r.sampled_count,
      h.retirement_begin_ns,h.retirement_end_ns,h.retirements,
      least(h.retirement_begin_ns,d.completed_callback_received_ns,w.callback_received_ns) as first_handler_ns,
      f.iteration_id,f.phase as origin_phase,f.ui_command_id=w.command_id as presentation_command,
      f.next_interval_ns, f.interval_ns, f.probe_kind as frame_probe_kind, f.started as frame_captured,
      case when w.view_kind=3 and f.attempts=1 then f.transaction_id end as transaction_id,
      case when w.view_kind=3 and f.attempts=1 then f.probe_id end as probe_id,
      case when w.view_kind=3 and f.attempts=1 then f.face end as face,
      case when w.view_kind=3 and f.attempts=1 then f.radiance end as radiance,
      case when w.view_kind=3 then f.probe_kind end as probe_kind,
      case when w.view_kind=3 then f.new_transaction end as new_transaction,
      false as explicit_enqueue_used, null::bigint as enqueue_begin_ns,null::bigint as enqueue_end_ns
  from wrapper w
  left join fx_submit a using (command_id)
  left join fx_threads t using (command_id)
  left join fx_encode e using (command_id)
  left join fx_scheduled s using (command_id)
  left join fx_completed d using (command_id)
  left join fx_commit_cpu c using (command_id)
  left join fx_resources r using (command_id)
  left join pacing_command q using (command_id)
  left join pacing_submit p using (command_id)
  left join batches b using (command_id)
  left join retirement h using (command_id)
  left join frames f on f.frame_id=w.frame_id
)
select t.*, ph.phase as commit_phase,
   elapsed(create_begin_ns,create_end_ns) as creation_ns,
   elapsed(create_native_start_ns,create_native_end_ns) as native_creation_ns,
   elapsed(create_begin_ns,commit_begin_ns) as creation_to_commit_ns,
   elapsed(first_encoder_begin_ns,last_encoder_end_ns) as encoding_ns,
   elapsed(last_encoder_end_ns,outer_start_ns) as encoder_to_outer_ns,
   elapsed(last_encoder_end_ns,native_commit_begin_ns) as encoder_to_native_ns,
   elapsed(enqueue_end_ns,native_commit_begin_ns) as enqueue_to_commit_ns,
   elapsed(admission_start_ns,admission_end_ns) as admission_ns,
   elapsed(queue_mutex_start_ns,queue_mutex_end_ns) as queue_lock_ns,
   elapsed(mutex_start_ns,mutex_end_ns) as scheduler_lock_ns,
   elapsed(outer_start_ns,outer_end_ns) as outer_commit_ns,
   elapsed(native_commit_begin_ns,native_commit_end_ns) as native_commit_ns,
   elapsed(native_cpu_start_ns,native_cpu_end_ns) as native_cpu_ns,
   elapsed(submit_cpu_begin_ns,submit_cpu_end_ns) as submit_cpu_ns,
   elapsed(resource_prepare_start_ns,resource_prepare_end_ns) as resource_prepare_ns,
   elapsed(resource_publish_start_ns,resource_publish_end_ns) as resource_publish_ns,
   elapsed(native_commit_end_ns,scheduled_callback_received_ns) as return_to_scheduled_ns,
   elapsed(native_commit_end_ns,kernel_start_ns) as return_to_kernel_ns,
   elapsed(kernel_start_ns,kernel_end_ns) as kernel_ns,
   elapsed(kernel_end_ns,gpu_start_ns) as kernel_end_to_gpu_start_ns,
   elapsed(scheduled_callback_received_ns,gpu_start_ns) as scheduled_to_gpu_start_ns,
   elapsed(commit_begin_ns,gpu_start_ns) as entry_to_gpu_ns,
   elapsed(commit_end_ns,gpu_start_ns) as return_to_gpu_ns,
   elapsed(native_commit_begin_ns,gpu_start_ns) as native_entry_to_gpu_ns,
   elapsed(native_commit_end_ns,gpu_start_ns) as native_return_to_gpu_ns,
   elapsed(gpu_start_ns,gpu_end_ns) as gpu_execution_ns,
   elapsed(gpu_end_ns,completed_callback_received_ns) as gpu_to_callback_ns,
   elapsed(gpu_end_ns,first_handler_ns) as gpu_to_first_handler_ns,
   elapsed(completed_callback_received_ns,retirement_begin_ns) as callback_to_retire_ns,
   elapsed(retirement_begin_ns,retirement_end_ns) as retirement_span_ns,
   greatest(entry_to_gpu_ns,return_to_gpu_ns,native_entry_to_gpu_ns,native_return_to_gpu_ns) as longest_delay_ns
from timing t asof left join phases ph on ph.start_ns<=t.commit_begin_ns;

-- Last observed writer and immediately preceding use per native identity. This is a sampled
-- history, not a Metal hazard graph. Resolve ties by command ID, keep uncertain order flagged.
create table dependencies as
with observed as (
  select u.*,l.queue_id,l.resource_serial,l.queue_submission_index,l.native_commit_begin_ns,l.gpu_start_ns,l.gpu_end_ns,
    (l.resource_serial>0) as tracked_order,
    last_value(u.command_id ignore nulls) over history as prior_use_id,
    last_value(case when u.access_flags & 2>0 then u.command_id end ignore nulls) over history as prior_writer_id
  from fx_use u join lifecycle l using(command_id)
  where u.backing_identity>0 and l.queue_id>0
  window history as (partition by l.queue_id,u.backing_identity,u.generation order by
      l.queue_submission_index,l.native_commit_begin_ns,u.command_id,u.sequence rows between unbounded preceding and 1 preceding)
)
select o.*,p.access_flags as prior_access,p.gpu_end_ns as prior_gpu_end_ns,
      w.gpu_end_ns as writer_gpu_end_ns,
      p.gpu_end_ns>o.native_commit_begin_ns as prior_in_flight,
      w.gpu_end_ns>o.native_commit_begin_ns as writer_in_flight,
      w.gpu_end_ns-o.gpu_start_ns as writer_end_relative_ns
from observed o left join (select command_id,backing_identity,generation,max(access_flags) as access_flags,
    max(gpu_end_ns) as gpu_end_ns from observed group by all) p
    on p.command_id=o.prior_use_id and p.backing_identity=o.backing_identity and p.generation=o.generation
left join wrapper w on w.command_id=o.prior_writer_id;

create table resource_summary as
select command_id,count(*) as use_rows,count(prior_use_id) as reused_uses,
  countif(writer_in_flight) as pending_writers,countif(prior_in_flight) as pending_prior_uses,
  max(writer_gpu_end_ns) as latest_sampled_writer_end_ns
from dependencies group by command_id;

-- Union of observed GPU execution envelopes. Only internal gaps have two observed endpoints.
create table gpu_union as
with prior as (
  select command_id,gpu_start_ns,gpu_end_ns,
    max(gpu_end_ns) over(order by gpu_start_ns,command_id rows between unbounded preceding and 1 preceding) as prior_end
  from wrapper where gpu_time_valid
), grouped as (
  select *,sum((prior_end is null or gpu_start_ns>prior_end)::int) over(order by gpu_start_ns,command_id) as island from prior
), segments as (
  select island,min(gpu_start_ns) as start_ns,max(gpu_end_ns) as end_ns,
    first(command_id order by gpu_start_ns,command_id) as first_id,first(command_id order by gpu_end_ns desc,command_id) as last_id,
    count(*) as envelopes from grouped group by island
)
select *,sum(end_ns-start_ns) over(order by island)::bigint as cumulative_ns,
   lead(start_ns) over(order by island) as next_start_ns,lead(first_id) over(order by island) as next_id
from segments;
