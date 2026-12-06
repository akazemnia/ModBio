export function parseLine(line) {
  if (/^MODBIO\/1 CALIBRATED=[01]$/.test(line)) return {type:'identity', calibrated:line.endsWith('1')};
  if (line.startsWith('FAULT ')) return {type:'fault', message:line.slice(6)};
  const m = line.match(/^Motor 1 \| PWM=(\d+) \| signed counts=(-?\d+) \| total edges=(\d+)(?: \| total rotations=([\d.]+) \| net rotations=(-?[\d.]+) \| signed RPM=(-?[\d.]+)| \| set countsPerOutputRev to calculate rev\/RPM)$/);
  if (!m) return null;
  const pwm=Number(m[1]), counts=Number(m[2]), edges=Number(m[3]), rpm=m[6]===undefined?null:Number(m[6]);
  if (pwm>255 || !Number.isSafeInteger(counts) || !Number.isSafeInteger(edges) || (rpm!==null && !Number.isFinite(rpm))) return null;
  return {type:'status', pwm, counts, edges, rpm};
}
export function powerCommand(percent) {
  if (!Number.isFinite(percent) || percent<0 || percent>100) throw new Error('Enter power from 0 to 100%.');
  return `M1 ${Math.round(percent*255/100)}`;
}
export function volumeMl(size, custom, unit) {
  const value=size==='custom'?Number(custom)*(unit==='L'?1000:1):Number(size);
  if (!Number.isFinite(value) || value<=0 || value>1000000) throw new Error('Enter a reactor size above 0 and up to 1,000 L.');
  return value;
}
export function csv(rows) {
  const keys=['timestamp','experiment_id','reactor_capacity_ml','source','temperature_c','target_c','motor_pwm','encoder_counts','rpm','rpm_calibrated','thermal_output'];
  const quote=x=>'"'+String(x??'').replaceAll('"','""')+'"';
  return keys.join(',')+'\r\n'+rows.map(r=>keys.map(k=>quote(r[k])).join(',')).join('\r\n')+'\r\n';
}
