import 'reflect-metadata';
import 'dotenv/config';
import { Module } from '@nestjs/common';
import { NestFactory } from '@nestjs/core';
import { PrismaService } from './prisma.service';
import { CatalogController } from './catalog.controller';
import { LicenceController } from './licence.controller';
import { AccountController } from './account.controller';
import { AdminController, AdminPageController } from './admin.controller';
import { HealthController } from './health.controller';
const contract = require('../lib/catalog.cjs') as {configuration(env:NodeJS.ProcessEnv):{host:string;port:number;preview:boolean}};

@Module({providers:[PrismaService],controllers:[CatalogController,HealthController,AccountController,LicenceController,AdminController,AdminPageController]})
class AppModule {}

async function bootstrap() {
  const config=contract.configuration(process.env);
  const accounts=require('../lib/accounts.cjs').configuration(process.env);
  require('../lib/licences.cjs').configuration(process.env, accounts);
  require('../lib/admin.cjs').configuration(process.env, accounts);
  const app=await NestFactory.create(AppModule,{logger:['log','warn','error'],abortOnError:false});
  app.getHttpAdapter().getInstance().disable('x-powered-by');
  app.use(['/admin','/v1/admin'], (_req:unknown,res:{setHeader(name:string,value:string):void},next:()=>void)=>{
    res.setHeader('Cache-Control','no-store');
    res.setHeader('X-Content-Type-Options','nosniff');
    res.setHeader('Referrer-Policy','no-referrer');
    res.setHeader('X-Frame-Options','DENY');
    next();
  });
  app.enableShutdownHooks();
  await app.listen(config.port,config.host);
  if(config.preview) console.warn('Unsigned developer-preview catalog is enabled; do not publish as a production trust source.');
}
bootstrap().catch((error: unknown) => {
  const e = error as {
    name?: string;
    code?: string;
    errorCode?: string;
  };

  const safeValue = (value: unknown): string =>
    typeof value === 'string' &&
    /^[A-Za-z0-9_.-]{1,80}$/.test(value)
      ? value
      : 'UNKNOWN';

  const code = safeValue(e?.errorCode ?? e?.code);
  const type = safeValue(e?.name);

  console.error('[Eleeveon Services] Startup failed.');
  console.error('[Startup] Error type:', type);
  console.error('[Startup] Error code:', code);

  const hints: Record<string, string> = {
    P1000: 'Database authentication failed.',
    P1001: 'Database server is unreachable.',
    P1002: 'Database connection timed out.',
    P1003: 'Database does not exist.',
    P1010: 'Database access denied.',
    P1011: 'Database TLS connection failed.',
    P1017: 'Database server closed the connection.',
    P2021: 'Required database table is missing.',
    P2024: 'Database connection pool timed out.',
    EADDRINUSE: 'Server port is already in use.',
    EADDRNOTAVAIL: 'Server bind address is unavailable.',
    EACCES: 'Server binding permission denied.',
    ENOTFOUND: 'Hostname could not be resolved.',
    ETIMEDOUT: 'Network connection timed out.'
  };

  console.error(
    '[Startup] Diagnosis:',
    hints[code] ?? 'Further investigation required.'
  );

  process.exit(1);
});
