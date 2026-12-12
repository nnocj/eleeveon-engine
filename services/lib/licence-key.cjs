'use strict';
// Run on a protected publisher machine. Only the public config is printed.
const crypto=require('node:crypto'),fs=require('node:fs');
const {publicKey}=require('./licences.cjs');
try {
  const [command,path,output]=process.argv.slice(2);
  if(!path||!['generate','public'].includes(command)||![4,5].includes(process.argv.length))throw Error('Usage: node lib/licence-key.cjs generate|public PATH_TO_PRIVATE_KEY [PUBLIC_CONFIG_OUTPUT]');
  if(command==='generate'){
    const {privateKey}=crypto.generateKeyPairSync('rsa',{modulusLength:3072,publicExponent:65537});
    fs.writeFileSync(path,privateKey.export({type:'pkcs8',format:'pem'}),{flag:'wx',mode:0o600});
  }
  const k=crypto.createPrivateKey(fs.readFileSync(path));
  const config=JSON.stringify({schemaVersion:1,enabled:true,key:publicKey(k)},null,2)+'\n';
  if(output){fs.writeFileSync(output,config,{flag:'wx',encoding:'utf8'});console.log('Public licence configuration written.');}
  else process.stdout.write(config);
} catch(e){console.error('Licence key operation failed: '+e.message);process.exitCode=1;}
