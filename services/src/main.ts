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

let startupStage = 'initialization';

async function bootstrap() {
  startupStage = 'catalog configuration';
  const config=contract.configuration(process.env);
  startupStage = 'accounts configuration';
  const accounts=require('../lib/accounts.cjs').configuration(process.env);
  startupStage = 'licences configuration';
  require('../lib/licences.cjs').configuration(process.env, accounts);
  startupStage = 'admin configuration';
  require('../lib/admin.cjs').configuration(process.env, accounts);
  startupStage = 'NestJS initialization';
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
  startupStage = 'HTTP server startup';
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
  console.error('[Startup] Failed stage:', startupStage);

  const message = error instanceof Error ? error.message : '';

  const safeConfigMessages = [
    'Invalid ENABLE_ACCOUNTS',
    'Expected HTTPS base URL without trailing slash',
    'Invalid HTTPS base URL',
    'Configure resource client credentials'
  ];

  if (safeConfigMessages.includes(message)) {
    console.error('[Startup] Configuration error:', message);
  }

  if (startupStage === 'accounts configuration') {
    const secret = process.env.OIDC_RESOURCE_CLIENT_SECRET ?? '';

    console.error('[Startup] Account configuration checks:', {
      accountsEnabled: process.env.ENABLE_ACCOUNTS === 'true',
      issuerPresent: Boolean(process.env.OIDC_ISSUER),
      issuerHasTrailingSlash:
        (process.env.OIDC_ISSUER ?? '').endsWith('/'),
      clientIdCorrect:
        process.env.OIDC_RESOURCE_CLIENT_ID === 'eleeveon-services',
      secretPresent: Boolean(secret),
      secretLengthValid:
        secret.length >= 16 && secret.length <= 1024,
      secretHasControlCharacters:
        /[\x00-\x1f\x7f]/.test(secret)
    });
  }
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
