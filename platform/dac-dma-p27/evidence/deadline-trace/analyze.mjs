export function analyze(trace, expected) {
  // 128/24000 seconds = 16000/3 microseconds, exact.
  const cap=100000, maxUs=1e12;
  const fail=m=>{throw new Error(m)};
  const int=(v,min,max,name)=>{if(!Number.isSafeInteger(v)||v<min||v>max)fail(name);return v};
  const sha=(v,n)=>{if(typeof v!=="string"||!new RegExp("^[0-9a-f]{"+n+"}$").test(v))fail("identity format");return v};
  if(!trace||!expected||trace.schema!=="p27-service-trace-v1")fail("schema");
  for(const [key,n] of [["source_sha",40],["artifact_sha256",64]]) {
    if(sha(trace[key],n)!==sha(expected[key],n))fail("identity mismatch: "+key);
  }
  if(trace.origin!=="synthetic"&&trace.origin!=="declared-target-log")fail("origin");
  if(trace.clock!=="extended-monotonic-us-floor"||trace.frames!==128||trace.sample_rate!==24000)fail("profile");
  const count=int(trace.expected_blocks,1,cap,"expected_blocks");
  const epoch=int(trace.epoch_us,0,maxUs,"epoch");
  if(epoch+Math.ceil(count*16000/3)>maxUs)fail("capture horizon");
  const drops=int(trace.capture_dropped,0,cap,"capture_dropped");
  const underruns=int(trace.reported_underruns,0,cap,"reported_underruns");
  if(!Array.isArray(trace.rows)||trace.rows.length>count)fail("row count");
  const service=[],dispatch=[],completion=[];
  let previous=-1,lastFinish=epoch,late=0,uncertain=0,early=0,largestGap=0;
  for(const row of trace.rows) {
    if(!row||typeof row!=="object")fail("row");
    const seq=int(row.seq,0,count-1,"seq");
    if(seq<=previous)fail("duplicate/out-of-order seq");
    largestGap=Math.max(largestGap,seq-previous-1);
    const start=int(row.start_us,epoch,maxUs,"start");
    const finish=int(row.finish_us,start,maxUs,"finish");
    if(start<lastFinish)fail("overlapping serial worker intervals");
    const release=epoch*3+seq*16000, deadline=release+16000;
    const offset=start*3-release;
    if((start+1)*3<=release)early++;
    service.push(finish-start);
    dispatch.push(offset);
    completion.push(finish*3-release);
    // strict-before deadline; floor-quantized clock leaves a narrow uncertainty.
    if(finish*3>=deadline)late++;
    else if((finish+1)*3>deadline)uncertain++;
    previous=seq;lastFinish=finish;
  }
  largestGap=Math.max(largestGap,count-previous-1);
  const missing=count-trace.rows.length;
  const complete=missing===0&&drops===0;
  const stats=a=>{
    if(!a.length)return null;
    a.sort((x,y)=>x-y);
    const at=p=>a[Math.ceil(a.length*p)-1];
    return {min:a[0],p50:at(.5),p95:at(.95),p99:at(.99),max:a[a.length-1]};
  };
  return {schema:"p27-service-receipt-v1",source_sha:trace.source_sha,artifact_sha256:trace.artifact_sha256,
    declared_origin:trace.origin,provenance_verified:false,period_us:{numerator:16000,denominator:3},
    expected_blocks:count,observed_blocks:trace.rows.length,missing_blocks:missing,largest_missing_run:largestGap,
    capture_dropped:drops,reported_underruns:underruns,definite_deadline_misses:late,quantization_uncertain:uncertain,
    early_starts:early,service_us:stats(service),dispatch_offset_thirds_us:stats(dispatch),
    completion_offset_thirds_us:stats(completion),
    disposition:!complete?"INCOMPLETE":late||underruns||early?"OBSERVED_ANOMALIES":uncertain?"CLOCK_RESOLUTION_INDETERMINATE":"NO_OBSERVED_SERVICE_MISSES",
    physical_audio:"NOT_EVALUATED",dma_underrun_inference:"NONE",
    limitations:"Declared serial service timestamps only; not DMA EOF, audio output, target execution or proof of source/artifact custody."};
}
