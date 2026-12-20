'use strict';
const allowed = url => { try { const u = new URL(url); return ['http:', 'https:'].includes(u.protocol) && ['/','/captures'].includes(u.pathname); } catch { return false; } };
chrome.action.onClicked.addListener(async tab => {
    try {
        if (!allowed(tab.url)) throw Error('Open the MEX68KECB main portal first.');
        const [check] = await chrome.scripting.executeScript({target:{tabId:tab.id},func:()=>!!document.querySelector('meta[name="mex-capture-web61"]')});
        if (!check.result) throw Error('Not a compatible portal.');
        await chrome.scripting.executeScript({target:{tabId:tab.id},files:['bridge.js']});
        await chrome.action.setBadgeText({tabId:tab.id,text:'OK'});
    } catch (e) {
        if (tab.id !== undefined) await chrome.action.setBadgeText({tabId:tab.id,text:'!'});
        console.warn('Capture Web:', e.message);
    }
});
let inFlight = false;
async function active(sender) {
    const [tab] = await chrome.tabs.query({active:true,windowId:sender.tab.windowId});
    const win = await chrome.windows.get(sender.tab.windowId);
    return win.focused && tab?.id === sender.tab.id && tab.url === sender.url;
}
chrome.runtime.onMessage.addListener((message,sender,reply) => {
    if (message?.type !== 'MEX_CAPTURE61' || sender.frameId !== 0 || !sender.tab || !allowed(sender.url)) return false;
    if (inFlight) { reply({error:'Capture already running'}); return false; }
    inFlight = true;
    (async()=>{
        try {
            if (!(await active(sender))) throw Error('Keep the portal tab visible and active.');
            const image = await chrome.tabs.captureVisibleTab(sender.tab.windowId,{format:'png'});
            if (!(await active(sender))) throw Error('Tab changed during capture; image discarded.');
            reply({image});
        } catch(e) { reply({error:e.message}); }
        finally { inFlight=false; }
    })();
    return true;
});
