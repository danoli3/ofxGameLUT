// Node >=22, no packages. Connect only to your isolated local test browser.
// Start Chrome with --headless --remote-debugging-port=9237 and a temporary profile.
const url = process.argv[2] || 'http://localhost:8060/example_opengles/index.html';
const port = process.argv[3] || '9237';
const screenshot = process.argv[4];
const tabs = await (await fetch(`http://localhost:${port}/json/list`)).json();
const tab = tabs.find(t => t.type === 'page');
if (!tab) throw new Error('No test browser tab');
const ws = new WebSocket(tab.webSocketDebuggerUrl);
await new Promise((resolve, reject) => { ws.onopen=resolve; ws.onerror=reject; });
let id = 0;
let collecting = false;
const pending = new Map();
ws.onmessage = ({data}) => {
    const m = JSON.parse(data);
    if (m.id) { const p=pending.get(m.id); pending.delete(m.id); m.error ? p.reject(m.error) : p.resolve(m.result); }
    if (collecting && m.method === 'Runtime.consoleAPICalled') console.log('console:', m.params.args.map(a=>a.value ?? a.description).join(' '));
    if (collecting && m.method === 'Runtime.exceptionThrown') console.error('exception:', JSON.stringify(m.params.exceptionDetails));
};
const send = (method, params={}) => new Promise((resolve,reject) => {
    const n=++id; pending.set(n,{resolve,reject}); ws.send(JSON.stringify({id:n,method,params}));
});
try {
    await send('Runtime.enable');
    await send('Page.enable');
    await send('Network.enable');
    await send('Network.setCacheDisabled',{cacheDisabled:true});
    collecting = true;
    await send('Page.navigate',{url});
    const deadline=Date.now()+45000;
    let result='';
    while (Date.now()<deadline) {
        const r=await send('Runtime.evaluate',{expression:"document.getElementById('lut-validation')?.textContent || ''",returnByValue:true});
        result=r.result?.value || '';
        if (result) break;
        await new Promise(resolve=>setTimeout(resolve,300));
    }
    console.log(result || 'FAIL timed out waiting for validation');
    if (!result.startsWith('PASS ')) process.exitCode=1;
    if (result.startsWith('PASS ')) {
        console.log('browser:',JSON.stringify(await send('Browser.getVersion')));
        const driver=await send('Runtime.evaluate',{expression:"(()=>{const c=Module.canvas;const gl=c.getContext('webgl2')||c.getContext('webgl');const e=gl.getExtension('WEBGL_debug_renderer_info');return e?gl.getParameter(e.UNMASKED_RENDERER_WEBGL):gl.getParameter(gl.RENDERER);})()",returnByValue:true});
        console.log('renderer:',driver.result?.value);
        await send('Emulation.setDeviceMetricsOverride',{width:960,height:600,deviceScaleFactor:1,mobile:false});
        await new Promise(resolve=>setTimeout(resolve,500));
        const resized=await send('Runtime.evaluate',{expression:"[Module.canvas.width,Module.canvas.height]",returnByValue:true});
        const size=resized.result?.value;
        if (size?.[0]!==960 || size?.[1]!==600) throw new Error('Canvas resize failed: '+JSON.stringify(size));
        console.log('PASS browser resize to 960x600');
        await send('Emulation.clearDeviceMetricsOverride');
    }
    if (screenshot && result.startsWith('PASS ')) {
        await new Promise(resolve=>setTimeout(resolve,500));
        const shot=await send('Page.captureScreenshot',{format:'png'});
        const {writeFile}=await import('node:fs/promises');
        await writeFile(screenshot,Buffer.from(shot.data,'base64'));
    }
} finally { ws.close(); }
