import { analyze } from "./analyze.mjs";
function runTests(analyze) {
  const expected={source_sha:"a".repeat(40),artifact_sha256:"b".repeat(64)};
  const fixture=()=>({schema:"p27-service-trace-v1",...expected,origin:"synthetic",clock:"extended-monotonic-us-floor",frames:128,sample_rate:24000,epoch_us:100,expected_blocks:3,capture_dropped:0,reported_underruns:0,rows:[{seq:0,start_us:100,finish_us:200},{seq:1,start_us:5434,finish_us:5500},{seq:2,start_us:10767,finish_us:10800}]});
  const out=[];
  function check(name,body){if(!body())throw Error("FAIL "+name);out.push("PASS "+name);}
  function rejects(mutate,pattern){let t=fixture();mutate(t);try{analyze(t,expected);return false}catch(e){return e.message.includes(pattern)}}
  check("complete nominal",()=>{let r=analyze(fixture(),expected);return r.disposition==="NO_OBSERVED_SERVICE_MISSES"&&r.service_us.max===100&&r.completion_offset_thirds_us.max===300&&!r.provenance_verified});
  check("exact rational period over 9000 blocks",()=>{let t=fixture();t.expected_blocks=9000;t.rows=Array.from({length:9000},(_,seq)=>{let start_us=t.epoch_us+Math.ceil(seq*16000/3);return {seq,start_us,finish_us:start_us+100}});let r=analyze(t,expected);return r.definite_deadline_misses===0&&r.dispatch_offset_thirds_us.max===2});
  check("strict deadline equality",()=>{let t=fixture();t.rows[2].finish_us=16100;return analyze(t,expected).definite_deadline_misses===1});
  check("floor timestamp uncertainty",()=>{let t=fixture();t.rows[0].finish_us=5433;let r=analyze(t,expected);return r.quantization_uncertain===1&&r.disposition==="CLOCK_RESOLUTION_INDETERMINATE"});
  check("late service despite short execution",()=>{let t=fixture();t.rows[2]={seq:2,start_us:16101,finish_us:16102};let r=analyze(t,expected);return r.definite_deadline_misses===1&&r.disposition==="OBSERVED_ANOMALIES"});
  check("missing prefix/suffix and internal gaps",()=>{let t=fixture();t.expected_blocks=7;t.rows=[{seq:2,start_us:10800,finish_us:10900},{seq:4,start_us:21500,finish_us:21600}];let r=analyze(t,expected);return r.missing_blocks===5&&r.largest_missing_run===2&&r.disposition==="INCOMPLETE"});
  check("explicit recorder drop",()=>{let t=fixture();t.capture_dropped=1;return analyze(t,expected).disposition==="INCOMPLETE"});
  check("explicit underrun is not inferred from timing",()=>{let t=fixture();t.reported_underruns=1;let r=analyze(t,expected);return r.reported_underruns===1&&r.definite_deadline_misses===0&&r.disposition==="OBSERVED_ANOMALIES"});
  check("early start not concealed",()=>{let t=fixture();t.rows[1].start_us=5432;return analyze(t,expected).early_starts===1});
  check("empty capture is incomplete",()=>{let t=fixture();t.rows=[];let r=analyze(t,expected);return r.service_us===null&&r.missing_blocks===3&&r.disposition==="INCOMPLETE"});
  check("wrong identity refusal",()=>rejects(t=>t.source_sha="c".repeat(40),"identity mismatch"));
  check("wrong artifact refusal",()=>rejects(t=>t.artifact_sha256="c".repeat(64),"identity mismatch"));
  check("wrong sample rate refusal",()=>rejects(t=>t.sample_rate=48000,"profile"));
  check("duplicate sequence refusal",()=>rejects(t=>t.rows[1].seq=0,"duplicate"));
  check("overlapping serial worker refusal",()=>rejects(t=>t.rows[0].finish_us=5500,"overlapping"));
  check("invalid timestamp refusal",()=>rejects(t=>t.rows[1].start_us=99,"start"));
  check("unextended clock refusal",()=>rejects(t=>t.clock="uint32-us","profile"));
  check("oversized capture refusal",()=>rejects(t=>t.expected_blocks=100001,"expected_blocks"));
  check("horizon overflow refusal",()=>rejects(t=>t.epoch_us=1e12,"capture horizon"));
  return out;
}
for (const line of runTests(analyze)) console.log(line);
