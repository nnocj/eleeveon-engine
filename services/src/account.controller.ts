import { Controller, Headers, Header, Post, ServiceUnavailableException, UnauthorizedException } from '@nestjs/common';
import { PrismaService } from './prisma.service';
const auth = require('../lib/accounts.cjs') as {
  configuration(env:NodeJS.ProcessEnv): unknown;
  authenticate(header:string|undefined,config:unknown):Promise<{issuer:string;subject:string}>;
  authenticateSession(header:string|undefined,config:unknown,fetcher:typeof fetch|undefined,clients:string[]):Promise<{identity:{issuer:string;subject:string};expiresAt:number;profile?:{name?:string;email?:string;emailVerified?:boolean}}>;
  InvalidToken: new (...args:any[])=>Error;
};
const library = require('../lib/account-library.cjs') as {
  snapshot(db:PrismaService,accountId:string):Promise<unknown>;
};
@Controller('v1')
export class AccountController {
  constructor(private readonly db:PrismaService) {}
  @Post('account/session')
  @Header('Cache-Control','no-store')
  async session(@Headers('authorization') header:string|undefined) {
    const config=auth.configuration(process.env);
    if(!config) throw new ServiceUnavailableException('Accounts are not configured');
    let session;
    try {session=await auth.authenticateSession(header,config,undefined,['eleeveon-hub-desktop','eleeveon-hub-android']);}
    catch(error) {if(error instanceof auth.InvalidToken)throw new UnauthorizedException('Invalid or expired session');throw new ServiceUnavailableException('Account provider unavailable');}
    try {
      const account=await this.db.account.upsert({where:{issuer_subject:session.identity},create:session.identity,update:{},select:{id:true}});
      const result={schemaVersion:1,accountId:account.id,...(session.profile?{profile:session.profile}:{})};
      // M1: identical read-only snapshot for native and website clients.
      if(process.env.ENABLE_ACCOUNT_LIBRARY==='true'){
        try{return {...result,library:await library.snapshot(this.db,account.id)};}
        catch{return {...result,library:null};}
      }
      return result;
    } catch {throw new ServiceUnavailableException('Account database unavailable');}
  }
  @Post('account/web-session')
  @Header('Cache-Control','no-store')
  async webSession(@Headers('authorization') header:string|undefined) {
    const config=auth.configuration(process.env);
    if(!config || process.env.ENABLE_WEB_ACCOUNTS!=='true') throw new ServiceUnavailableException('Web accounts are not configured');
    let session;
    try {session=await auth.authenticateSession(header,config,undefined,['eleeveon-website']);}
    catch(error) {if(error instanceof auth.InvalidToken)throw new UnauthorizedException('Invalid or expired session');throw new ServiceUnavailableException('Account provider unavailable');}
    try {
      const account=await this.db.account.upsert({where:{issuer_subject:session.identity},create:session.identity,update:{},select:{id:true}});
      const result={schemaVersion:1,accountId:account.id,expiresAt:session.expiresAt,...(session.profile?{profile:session.profile}:{})};
      // Read-only optional snapshot, scoped to the introspected identity.
      if(process.env.ENABLE_ACCOUNT_LIBRARY==='true'){
        try{return {...result,library:await library.snapshot(this.db,account.id)};}
        catch{return {...result,library:null};}
      }
      return result;
    } catch {throw new ServiceUnavailableException('Account database unavailable');}
  }
}
