// This model only creates example data. It is NOT a physical model or a driver.
export class DemoReactor {
  constructor() {
    this.seconds = 0;
    this.temperature = 24;
    this.target = 25;
    this.power = 0;
    this.rpm = 0;
    this.mode = 'off';
    this.output = 'off';
  }
  setPower(value) {
    if (!Number.isFinite(value) || value < 0 || value > 100) throw new Error('Use a power from 0 to 100%.');
    this.power = value;
  }
  setTarget(value) {
    if (!Number.isFinite(value) || value < 10 || value > 40) throw new Error('Use a demo target from 10 to 40 °C.');
    this.target = value;
  }
  setMode(mode) {
    if (!['off', 'heat', 'cool', 'auto'].includes(mode)) throw new Error('Unknown demo mode.');
    this.mode = mode;
    this.updateOutput();
  }
  updateOutput() {
    if (this.mode !== 'auto') { this.output = this.mode; return; }
    if (this.temperature < this.target - 0.2) this.output = 'heat';
    else if (this.temperature > this.target + 0.2) this.output = 'cool';
    else this.output = 'off';
  }
  stopAll() { this.setPower(0); this.setMode('off'); }
  step(seconds) {
    if (!Number.isFinite(seconds) || seconds <= 0) return;
    // Background tabs may be throttled. Demo time advances at most 2 s per tick.
    const dt = Math.min(seconds, 2);
    this.updateOutput();
    const thermalRate = this.output === 'heat' ? 0.06 : this.output === 'cool' ? -0.06 : 0;
    this.temperature += (thermalRate + (24 - this.temperature) * 0.006) * dt;
    this.rpm += (this.power * 6 - this.rpm) * (1 - Math.exp(-dt / 2));
    this.seconds += dt;
    this.updateOutput();
  }
  sample() {
    return {timestamp: new Date().toISOString(), source: 'SIMULATED',
      demo_time_s: Number(this.seconds.toFixed(2)), temperature_c: Number(this.temperature.toFixed(3)),
      target_c: this.target, motor_power_percent: this.power, rpm_simulated: Math.round(this.rpm),
      thermal_mode: this.mode, thermal_output: this.output};
  }
}

export function toCsv(rows) {
  const fields = ['timestamp', 'source', 'demo_time_s', 'temperature_c', 'target_c',
    'motor_power_percent', 'rpm_simulated', 'thermal_mode', 'thermal_output'];
  const cell = value => `"${String(value).replaceAll('"', '""')}"`;
  return [fields.join(','), ...rows.map(row => fields.map(key => cell(row[key])).join(','))].join('\r\n') + '\r\n';
}
