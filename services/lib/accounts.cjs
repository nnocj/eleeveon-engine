'use strict';
// OAuth 2.0 token introspection (RFC 7662) against a trusted OIDC provider.
// Narrow Keycloak profile. No parsing or trusting unverified JWT payloads.
const CLIENTS=Object.freeze(['eleeveon-hub-desktop','eleeveon-hub-android']);
class InvalidToken extends Error {}
class ProviderUnavailable extends Error {}
function httpsBase(value) {
  if(typeof value!=='string'||value.length>512||/[\x00-\x20\x7f\\]/.test(value)||!value.startsWith('https://')||value.endsWith('/')) throw Error('Expected HTTPS base URL without trailing slash');
  const u=new URL(value);
  if(u.protocol!=='https:'||!u.hostname||u.username||u.password||u.search||u.hash||u.href.replace(/\/$/,'')!==value) throw Error('Invalid HTTPS base URL');
  return value;
}
function configuration(env) {
  if(![undefined,'true','false'].includes(env.ENABLE_ACCOUNTS)) throw Error('Invalid ENABLE_ACCOUNTS');
  if(env.ENABLE_ACCOUNTS!=='true') return null;
  const issuer=httpsBase(env.OIDC_ISSUER), client=env.OIDC_RESOURCE_CLIENT_ID, secret=env.OIDC_RESOURCE_CLIENT_SECRET;
  if(client!=='eleeveon-services'||typeof secret!=='string'||secret.length<16||secret.length>1024||/[\x00-\x1f\x7f]/.test(secret)) throw Error('Configure resource client credentials');
  return {issuer,client,secret,endpoint:issuer+'/protocol/openid-connect/token/introspect'};
}
function bearer(header) {
  if(typeof header!=='string'||header.length>16384||!/^Bearer [A-Za-z0-9._~+/=-]+$/i.test(header)) throw new InvalidToken('Invalid bearer token');
  return header.slice(7);
}
function identity(data,config,now=Math.floor(Date.now()/1000),clients=CLIENTS) {
  if(!data||data.active!==true||data.iss!==config.issuer||data.typ!=='Bearer'||!Number.isSafeInteger(data.exp)||data.exp<=now|| (data.nbf!==undefined&&(!Number.isSafeInteger(data.nbf)||data.nbf>now))) throw new InvalidToken('Inactive or invalid token');
  const aud=typeof data.aud==='string'?[data.aud]:data.aud;
  if(!Array.isArray(aud)||!aud.includes(config.client)||!aud.every(x=>typeof x==='string')) throw new InvalidToken('Wrong audience');
  const client=data.azp??data.client_id;
  if(!clients.includes(client)||(data.azp!==undefined&&data.client_id!==undefined&&data.azp!==data.client_id)) throw new InvalidToken('Wrong authorized client');
  if(typeof data.sub!=='string'||!data.sub.trim()||data.sub.length>255||/[\x00-\x1f\x7f]/.test(data.sub)) throw new InvalidToken('Missing subject');
  return {issuer:config.issuer,subject:data.sub};
}
function formEncode(s){return new URLSearchParams({x:s}).toString().slice(2);}
// Only bounded display claims from the authenticated provider. Never use them as identifiers.
function displayProfile(data) {
  const safe=(v,max)=>typeof v==='string' && v.trim() && Buffer.byteLength(v,'utf8')<=max &&
    !/[\x00-\x1f\x7f\u202a-\u202e\u2066-\u2069]/u.test(v) ? v.trim() : undefined;
  const name=safe(data.name,120)||safe(data.preferred_username,120);
  const email=safe(data.email,254);
  if(!name&&!email) return undefined;
  return {...(name?{name}:{}),...(email?{email,emailVerified:data.email_verified===true}:{})};
}
async function authenticateSession(header,config,fetcher=fetch,clients=CLIENTS) {
  const token=bearer(header);
  if(!config) throw new ProviderUnavailable('Accounts not configured');
  let data;
  try {
    const r=await fetcher(config.endpoint,{method:'POST',redirect:'error',signal:AbortSignal.timeout(8000),headers:{'Authorization':'Basic '+Buffer.from(formEncode(config.client)+':'+formEncode(config.secret)).toString('base64'),'Content-Type':'application/x-www-form-urlencoded','Accept':'application/json'},body:new URLSearchParams({token,token_type_hint:'access_token'})});
    if(!r.ok||!r.body) throw Error('Provider error');
    const reader=r.body.getReader(); let size=0;const chunks=[];
    try {while(true){const {value,done}=await reader.read();if(done)break;size+=value.length;if(size>65536){await reader.cancel();throw Error('Oversize response');}chunks.push(Buffer.from(value));}}finally{reader.releaseLock();}
    data=JSON.parse(Buffer.concat(chunks).toString('utf8'));
  } catch {throw new ProviderUnavailable('Identity provider unavailable');}
  const verified=identity(data,config,Math.floor(Date.now()/1000),clients);
  const profile=displayProfile(data);
  return { identity:verified, expiresAt:data.exp, ...(profile?{profile}:{}) };
}
async function authenticate(header,config,fetcher=fetch,clients=CLIENTS) {
  return (await authenticateSession(header,config,fetcher,clients)).identity;
}
module.exports={configuration,bearer,identity,authenticate,authenticateSession,InvalidToken,ProviderUnavailable};
