import {parseLine, powerCommand} from './protocol.js';
export class MotorLink {
  constructor(onState,onStatus,onMessage) {
    Object.assign(this,{onState,onStatus,onMessage,port:null,reader:null,writer:null,ready:false,busy:false,closing:false,identified:false,lastStatus:0,chain:Promise.resolve()});
  }
  async write(command) {
    if (!this.writer) throw this.readError || new Error('USB connection closed before the command could be sent. Reconnect the Arduino.');
    const writer=this.writer;
    const task=this.chain.then(()=>writer.write(new TextEncoder().encode(command+'\n')));
    this.chain=task.catch(()=>{});
    let timer;
    try { await Promise.race([task,new Promise((_,reject)=>{timer=setTimeout(()=>reject(new Error('Arduino write timed out.')),1500);})]); }
    finally { clearTimeout(timer); }
  }
  async connect() {
    if(this.busy||this.port) return;
    if(!navigator.serial) throw new Error('For USB control, open this page in desktop Chrome or Edge. Demo works in this browser.');
    this.busy=true; this.readError=null; this.receivedLines=0; this.onState('Choose the Arduino USB port…');
    let stage='select';
    try {
      this.port=await navigator.serial.requestPort();
      stage='open';
      this.onState('Opening Arduino USB port…');
      await this.port.open({baudRate:115200});
      stage='handshake';
      this.onState('Checking Arduino sketch…');
      this.writer=this.port.writable.getWriter();
      this.reader=this.port.readable.getReader();
      this.identified=false; this.lastStatus=0; this.ready=false; this.closing=false;
      this.readTask=this.readLoop();
      const start=Date.now();
      while(!this.closing && Date.now()-start<7000) {
        if(this.readError) throw this.readError;
        await this.write('HELLO');
        if(this.identified) { await this.write('STOP'); await this.write('STATUS'); }
        if(this.identified && this.lastStatus && this.status.pwm===0) break;
        await new Promise(r=>setTimeout(r,350));
      }
      if(this.readError) throw this.readError;
      if(!this.identified) throw new Error(this.receivedLines ? 'The selected port is sending data, but it has not identified itself as ModBioMotor. Check that ModBioMotor was uploaded to this same USB port.' : 'The USB port opened, but no response arrived from ModBioMotor. Check the selected port and USB connection, then try again.');
      if(!this.lastStatus||this.status.pwm!==0||this.closing) throw new Error('ModBioMotor was detected, but a stopped-motor status was not received. Reconnect and keep this page open.');
      this.ready=true; this.onState('Connected · motor stopped');
      this.timer=setInterval(()=>this.tick(),500);
    } catch(error) {
      await this.disconnect();
      if(stage==='select' && error.name==='NotFoundError') throw new Error('No port selected. Click Connect Arduino, select the USB port, then Connect.');
      if(stage==='open') throw new Error(`Could not open the USB port. Close Arduino Serial Monitor, Serial Plotter, and any other dashboard tab using it, then reconnect. Browser detail: ${error.message}`);
      throw error;
    }
    finally {this.busy=false;}
  }
  async readLoop() {
    const decoder=new TextDecoder(); let buffer='';
    try {
      while(!this.closing) {
        const {value,done}=await this.reader.read(); if(done) break;
        buffer+=decoder.decode(value,{stream:true});
        let end;
        while((end=buffer.indexOf('\n'))>=0) {
          const line=buffer.slice(0,end).trim(); buffer=buffer.slice(end+1);
          this.receivedLines++;
          const parsed=parseLine(line);
          if(parsed?.type==='identity') {this.identified=true;this.calibrated=parsed.calibrated;}
          if(parsed?.type==='status' && this.identified) {this.status=parsed;this.lastStatus=Date.now();this.onStatus({...parsed,calibrated:this.calibrated});}
          if(parsed?.type==='fault') this.onMessage(parsed.message);
        }
        if(buffer.length>2048) throw new Error('Unexpected serial data.');
      }
      if(!this.closing) throw new Error('USB connection ended.');
    } catch(error) {
      if(!this.closing) {
        this.readError=new Error(`USB reading stopped: ${error.message}`);
        this.ready=false;
        this.onState('Disconnected · readings unavailable');
        // During connection, let connect() report the cause and own cleanup.
        // Otherwise asynchronous cleanup could clear its writer mid-handshake.
        if(!this.busy) {this.onMessage(this.readError.message);const failedPort=this.port;setTimeout(()=>{if(this.port===failedPort)this.disconnect();},0);}
      }
    } finally {this.reader?.releaseLock();this.reader=null;}
  }
  async tick() {
    if(this.ticking||!this.ready) return;
    this.ticking=true;
    try {
      if(Date.now()-this.lastStatus>2500) throw new Error('Readings stopped arriving. Motor connection closed.');
      await this.write('PING');
    } catch(error) {this.onMessage(error.message);await this.disconnect();}
    finally {this.ticking=false;}
  }
  async setPower(percent) {
    if(!this.ready||Date.now()-this.lastStatus>2500) throw new Error('Connect Arduino and wait for fresh readings first.');
    await this.write(powerCommand(percent)); await this.write('STATUS');
  }
  async stop() {if(this.writer) {await this.write('STOP');await this.write('STATUS');}}
  async disconnect() {
    if(this.closing) return;
    this.closing=true;this.ready=false;clearInterval(this.timer);
    try {if(this.writer) await this.write('STOP');} catch {}
    try {await this.reader?.cancel();await this.readTask;} catch {}
    try {this.writer?.releaseLock();} catch {}
    this.writer=null;
    try {await this.port?.close();} catch {}
    this.port=null;this.identified=false;this.lastStatus=0;
    this.onState('Disconnected · readings unavailable');this.closing=false;
  }
}
