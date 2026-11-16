import {DemoReactor, toCsv} from './simulator.js';

const reactor = new DemoReactor();
const byId = id => document.getElementById(id);
const history = [];
const records = [];
const MAX_RECORDS = 10000;
let logging = false;
let lastTick = performance.now();
const modeNames = {off: 'Off', heat: 'Heating', cool: 'Cooling', auto: 'Auto'};

function event(message) {
  byId('message').textContent = message;
  const item = document.createElement('li');
  const time = document.createElement('time');
  time.dateTime = new Date().toISOString();
  time.textContent = new Date().toLocaleTimeString([], {hour: '2-digit', minute: '2-digit', second: '2-digit'});
  const text = document.createElement('span');
  text.textContent = message;
  item.append(time, text);
  byId('events').prepend(item);
  while (byId('events').children.length > 12) byId('events').lastElementChild.remove();
}

function render() {
  byId('temperature').textContent = reactor.temperature.toFixed(1);
  byId('rpm').textContent = Math.round(reactor.rpm);
  byId('power-readout').textContent = `${reactor.power}%`;
  byId('target-readout').textContent = `${reactor.target.toFixed(1)} °C`;
  byId('thermal-state').textContent = modeNames[reactor.output];
  byId('thermal-mode').textContent = reactor.mode === 'auto' ? 'Auto · simulated target control' : 'Manual control';
  const seconds = Math.floor(reactor.seconds);
  byId('elapsed').textContent = `${String(Math.floor(seconds / 60)).padStart(2, '0')}:${String(seconds % 60).padStart(2, '0')}`;
  byId('logging-state').textContent = `${logging ? 'Recording' : 'Logging off'} · ${records.length} samples`;
  byId('logging').textContent = logging ? 'Stop logging' : 'Start logging';
  byId('logging').disabled = !logging && records.length >= MAX_RECORDS;
  byId('download').disabled = records.length === 0;
  document.querySelectorAll('[data-mode]').forEach(button => button.setAttribute('aria-pressed', String(button.dataset.mode === reactor.mode)));
  drawChart();
}

function svgElement(type, attributes, text) {
  const el = document.createElementNS('http://www.w3.org/2000/svg', type);
  for (const [key, value] of Object.entries(attributes)) el.setAttribute(key, value);
  if (text !== undefined) el.textContent = text;
  return el;
}

function drawChart() {
  const rows = history.filter(row => row.demo_time_s >= reactor.seconds - 300);
  const low = Math.floor(Math.min(reactor.target, ...rows.map(row => row.temperature_c)) - 1);
  const high = Math.ceil(Math.max(reactor.target, ...rows.map(row => row.temperature_c)) + 1);
  const end = Math.max(30, reactor.seconds);
  const start = Math.max(0, end - 300);
  const x = time => 43 + (time - start) / (end - start) * 661;
  const y = temp => 205 - (temp - low) / (high - low) * 185;
  byId('grid').replaceChildren();
  byId('ticks').replaceChildren();
  for (let i = 0; i <= 4; i++) {
    const temp = low + (high - low) * i / 4;
    byId('grid').append(svgElement('line', {x1: 43, y1: y(temp), x2: 704, y2: y(temp), stroke: '#e7ece5', 'stroke-width': 1}));
    byId('ticks').append(svgElement('text', {x: 32, y: y(temp) + 4, 'text-anchor': 'end', 'font-size': 11, fill: '#728073'}, temp.toFixed(1)));
    const time = start + (end - start) * i / 4;
    byId('ticks').append(svgElement('text', {x: x(time), y: 230, 'text-anchor': i === 4 ? 'end' : 'middle', 'font-size': 11, fill: '#728073'}, `${Math.round(time)}s`));
  }
  byId('target-path').setAttribute('d', `M43 ${y(reactor.target)} L704 ${y(reactor.target)}`);
  byId('temperature-path').setAttribute('d', rows.map((row, i) => `${i ? 'L' : 'M'}${x(row.demo_time_s).toFixed(2)} ${y(row.temperature_c).toFixed(2)}`).join(' '));
  byId('chart-description').textContent = `Simulated temperature is ${reactor.temperature.toFixed(1)} degrees Celsius. Target is ${reactor.target.toFixed(1)}. Showing ${rows.length} example samples.`;
  byId('sample-status').textContent = `${rows.length} demo samples`;
}

byId('power').addEventListener('input', () => { byId('power-value').textContent = `${byId('power').value}%`; });
byId('motor-form').addEventListener('submit', e => {
  e.preventDefault();
  reactor.setPower(Number(byId('power').value));
  event(`Simulated motor power set to ${reactor.power}%.`);
  render();
});
byId('motor-stop').addEventListener('click', () => {
  reactor.setPower(0); event('Simulated mixing stopped; demo RPM will settle to zero.'); render();
});
byId('target-form').addEventListener('submit', e => {
  e.preventDefault();
  try { reactor.setTarget(Number(byId('target').value)); reactor.updateOutput(); event(`Demo target set to ${reactor.target.toFixed(1)} °C.`); render(); }
  catch (error) { event(error.message); }
});
document.querySelectorAll('[data-mode]').forEach(button => button.addEventListener('click', () => {
  reactor.setMode(button.dataset.mode); event(`Simulated thermal mode: ${button.dataset.mode}.`); render();
}));
byId('stop-all').addEventListener('click', () => {
  reactor.stopAll(); event(`All demo outputs stopped.${logging ? ' Logging continues.' : ''}`); render();
});
byId('logging').addEventListener('click', () => {
  if (!logging && records.length >= MAX_RECORDS) return;
  logging = !logging;
  event(logging ? 'Recording demo samples. Download the CSV before closing or refreshing this page.' : 'Logging stopped. Your recorded demo samples are ready to download.');
  render();
});
byId('download').addEventListener('click', () => {
  if (!records.length) return;
  const url = URL.createObjectURL(new Blob([toCsv(records)], {type: 'text/csv;charset=utf-8;'}));
  const a = document.createElement('a');
  a.href = url; a.download = `reactor-DEMO-${new Date().toISOString().replaceAll(':', '-')}.csv`;
  document.body.append(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
  event(`Downloaded ${records.length} simulated samples. The file marks every row SIMULATED.`);
});
window.addEventListener('beforeunload', e => {
  if (records.length) { e.preventDefault(); e.returnValue = ''; }
});

event('Demo ready. No hardware connection. All simulated outputs start off.');
history.push(reactor.sample());
render();
setInterval(() => {
  const now = performance.now();
  reactor.step((now - lastTick) / 1000); lastTick = now;
  const sample = reactor.sample();
  history.push(sample);
  while (history.length > 302) history.shift();
  if (logging) {
    records.push(sample);
    if (records.length >= MAX_RECORDS) {
      logging = false; event('Logging stopped at 10,000 samples. Download the CSV, then refresh to begin a new demo session.');
    }
  }
  render();
}, 1000);
