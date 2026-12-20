'use strict';
(() => {
    if (!document.querySelector('meta[name="mex-capture-web61"]')) return;
    const emit = (kind,extra={}) => window.postMessage({channel:'MEX_WEB_CAPTURE61',kind,...extra},location.origin);
    if (globalThis.mexCapture61Connected) { emit('connected'); return; }
    globalThis.mexCapture61Connected = true;
    let busy=false;
    const enabled=()=>document.getElementById('wc61Shoot')?.dataset.enabled==='1';
    const frame=()=>new Promise(resolve=>requestAnimationFrame(resolve));
    async function shoot() {
        if (busy || !enabled()) return;
        busy=true;
        const button=document.getElementById('wc61Shoot');
        const live=document.getElementById('wc61Live');
        button.style.visibility='hidden';if(live)live.style.visibility='hidden';
        emit('start');
        try {
            await frame(); await frame();
            const result=await chrome.runtime.sendMessage({type:'MEX_CAPTURE61'});
            if (!result?.image) throw Error(result?.error||'No image from browser');
            emit('image',{image:result.image});
        } catch(e) {emit('error',{error:e.message,disconnected:/context invalidated|receiving end|message port|permission|activeTab/i.test(e.message)});}
        finally {button.style.visibility='';if(live)live.style.visibility='';busy=false;}
    }
    document.addEventListener('click',e=>{
        if(e.isTrusted && e.target.closest?.('#wc61Shoot') && enabled()) {e.preventDefault();e.stopImmediatePropagation();shoot();}
    },true);
    document.addEventListener('keydown',e=>{
        if(e.isTrusted && e.ctrlKey && e.altKey && e.code==='KeyK' && !e.repeat && enabled()) {
            e.preventDefault();e.stopImmediatePropagation();shoot();
        }
    },true);
    document.addEventListener('visibilitychange',()=>{if(!document.hidden){try{if(chrome.runtime.id)emit('connected');else emit('disconnected');}catch{emit('disconnected');}}});
    emit('connected');
})();
