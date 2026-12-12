'use strict';
const $=id=>document.getElementById(id);
const sections=['products','releases','accounts','entitlements','devices','activations','audit'];
let config,token=null,table='releases',page=0,more=false,busy=false;
const notice=s=>{$('status').textContent=s;$('stage-status').textContent=s;};
function clear(){token=null;$('workspace').hidden=true;$('login').hidden=false;$('logout').hidden=true;$('rows').replaceChildren();$('metrics').replaceChildren();$('head').replaceChildren();$('metadata').value='';}
function b64(bytes){return btoa(String.fromCharCode(...bytes)).replace(/\+/g,'-').replace(/\//g,'_').replace(/=+$/,'');}
function random(){return b64(crypto.getRandomValues(new Uint8Array(32)));}
async function signIn(){
  if(!config||location.href!==config.redirectUri)throw Error('Open the configured HTTPS administration URL.');
  const verifier=random(),state=random(),challenge=b64(new Uint8Array(await crypto.subtle.digest('SHA-256',new TextEncoder().encode(verifier))));
  sessionStorage.setItem('eleeveon.admin.pkce',JSON.stringify({verifier,state,created:Date.now(),issuer:config.issuer}));
  const query=new URLSearchParams({client_id:config.client,redirect_uri:config.redirectUri,response_type:'code',scope:'openid',state,code_challenge:challenge,code_challenge_method:'S256'});
  location.assign(config.issuer+'/protocol/openid-connect/auth?'+query);
}
async function callback(){
  const query=new URLSearchParams(location.search);
  if(!query.has('code')&&!query.has('error'))return false;
  const saved=sessionStorage.getItem('eleeveon.admin.pkce');sessionStorage.removeItem('eleeveon.admin.pkce');
  history.replaceState(null,'',config.redirectUri);
  const p=JSON.parse(saved||'null');
  if(query.has('error')||query.getAll('code').length!==1||query.getAll('state').length!==1||!p||p.state!==query.get('state')||p.issuer!==config.issuer||Date.now()-p.created>600000||Date.now()<p.created|| (query.has('iss')&&query.get('iss')!==config.issuer))throw Error('Sign-in cancelled or invalid. Sign in again.');
  const response=await fetch(config.issuer+'/protocol/openid-connect/token',{method:'POST',redirect:'error',credentials:'omit',cache:'no-store',body:new URLSearchParams({grant_type:'authorization_code',client_id:config.client,redirect_uri:config.redirectUri,code:query.get('code'),code_verifier:p.verifier})});
  if(!response.ok)throw Error('Token exchange failed.');
  const data=await response.json();
  if(typeof data.access_token!=='string'||data.access_token.length>16377||!/^Bearer$/i.test(data.token_type))throw Error('Invalid token response.');
  token=data.access_token;return true;
}
async function api(path,body){
  if(!token)throw Error('Sign in first.');
  const r=await fetch('/v1/admin/'+path,{method:body?'POST':'GET',credentials:'omit',redirect:'error',cache:'no-store',headers:{Authorization:'Bearer '+token,...(body?{'Content-Type':'application/json'}:{})},...(body?{body:JSON.stringify(body)}:{})});
  if(r.status===401||r.status===403){clear();throw Error('Session expired or administrator access denied.');}
  if(!r.ok){const e=await r.json().catch(()=>({}));throw Error(typeof e.message==='string'?e.message:'Request failed ('+r.status+').');}
  return r.json();
}
function node(tag,txt){const n=document.createElement(tag);n.textContent=String(txt??'—');return n;}
function button(label,fn){const b=node('button',label);b.addEventListener('click',()=>run(fn));return b;}
async function action(payload,label){if(!window.confirm(label))return;await api('actions',payload);await refresh();notice('Change recorded successfully.');}
function actions(row){const td=document.createElement('td');const add=(label,payload,message)=>td.append(button(label,()=>action(payload,message)));
  if(table==='products')add(row.visible?'Hide':'Show',{action:'set-visibility',productId:row.id,visible:!row.visible},'Change product visibility? This also affects catalog and future activation availability.');
  if(table==='releases'){
    if(row.state==='draft'&&config.preview)add('Publish preview',{action:'publish-preview',releaseId:row.id},'Publish this unsigned Developer Preview release? Its package URL and hash must already be verified.');
    if(row.state!=='withdrawn')add('Withdraw',{action:'withdraw',releaseId:row.id},'Withdraw this release from the catalog? This cannot be undone in the dashboard.');
  }
  if(table==='entitlements'&&!row.revokedAt)add('Revoke',{action:'revoke-entitlement',accountId:row.accountId,productId:row.productId},'Revoke this entitlement? Existing offline tickets may remain valid until expiry.');
  if(table==='devices'&&!row.revokedAt)add('Revoke',{action:'revoke-device',accountId:row.accountId,installationId:row.installationId},'Revoke this installation? Existing offline tickets may remain valid until expiry.');
  return td;
}
async function loadRows(){
  const data=await api('records/'+table+'?page='+page);more=data.hasMore;
  $('section-title').textContent=table[0].toUpperCase()+table.slice(1);$('stage').hidden=table!=='releases';$('page').textContent='Page '+(page+1);$('prev').disabled=page===0;$('next').disabled=!more;
  for(const b of $('tabs').children)b.setAttribute('aria-current',String(b.dataset.section===table));
  const keys=Object.keys(data.rows[0]||{});const head=document.createElement('tr');for(const k of keys)head.append(node('th',k));if(keys.length)head.append(node('th','Actions'));$('head').replaceChildren(head);$('rows').replaceChildren();
  if(!keys.length){const tr=document.createElement('tr');tr.append(node('td','No records on this page.'));$('rows').append(tr);return;}
  for(const row of data.rows){const tr=document.createElement('tr');for(const k of keys)tr.append(node('td',row[k]));tr.append(actions(row));$('rows').append(tr);}
}
async function refresh(){const data=await api('overview');$('metrics').replaceChildren();for(const k of sections){const div=document.createElement('div');div.className='metric';div.append(node('span',k[0].toUpperCase()+k.slice(1)),node('strong',data[k]));$('metrics').append(div);}await loadRows();}
async function run(fn){if(busy)return;busy=true;notice('');try{await fn();}catch(e){notice(e instanceof Error?e.message:'Request failed.');}finally{busy=false;}}
for(const s of sections){const b=button(s[0].toUpperCase()+s.slice(1),async()=>{table=s;page=0;await loadRows();});b.dataset.section=s;$('tabs').append(b);}
$('signin').onclick=()=>run(signIn);$('logout').onclick=()=>run(async()=>{clear();notice('Local session ended. Provider browser session may remain signed in.');});$('refresh').onclick=()=>run(refresh);$('prev').onclick=()=>run(async()=>{if(page>0){page--;await loadRows();}});$('next').onclick=()=>run(async()=>{if(more){page++;await loadRows();}});$('stage').onclick=()=>{$('metadata').value='';$('stage-status').textContent='';$('stage-dialog').showModal();};$('cancel-stage').onclick=()=>$('stage-dialog').close();$('submit-stage').onclick=()=>run(async()=>{let release;try{release=JSON.parse($('metadata').value);}catch{throw Error('Invalid JSON.');}await api('actions',{action:'stage',release});$('stage-dialog').close();$('metadata').value='';page=0;await refresh();notice('Draft staged.');});
run(async()=>{
  const r=await fetch('/admin/config',{cache:'no-store',credentials:'omit',redirect:'error'});if(!r.ok)throw Error('Administration is not configured.');config=await r.json();
  if(new URL(config.redirectUri).origin!==location.origin||new URL(config.redirectUri).pathname!==location.pathname||!window.isSecureContext)throw Error('Open the configured HTTPS administration URL.');
  $('signin').disabled=false;$('preview-note').textContent=config.preview?'Unsigned preview publishing enabled. Never use as a production trust source.':'Unsigned preview publishing disabled. Draft staging and withdrawal remain available.';
  if(await callback()){try{await refresh();}catch(e){clear();throw e;}$('login').hidden=true;$('workspace').hidden=false;$('logout').hidden=false;notice('Administrator session active.');}
});
