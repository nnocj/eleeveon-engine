CREATE TYPE "ReleaseState" AS ENUM ('draft', 'published', 'withdrawn');
CREATE TABLE "Product" (
  "id" VARCHAR(160) NOT NULL PRIMARY KEY,
  "name" VARCHAR(120) NOT NULL,
  "division" VARCHAR(20) NOT NULL CHECK ("division" IN ('applications','studio','engine')),
  "kind" VARCHAR(16) NOT NULL CHECK ("kind" IN ('native','pwa','planned')),
  "description" VARCHAR(1000) NOT NULL,
  "url" VARCHAR(2048),
  "visible" BOOLEAN NOT NULL DEFAULT TRUE,
  "createdAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
  "updatedAt" TIMESTAMP(3) NOT NULL
);
CREATE TABLE "Release" (
  "id" UUID NOT NULL PRIMARY KEY,
  "productId" VARCHAR(160) NOT NULL,
  "version" VARCHAR(120) NOT NULL,
  "platform" VARCHAR(16) NOT NULL CHECK ("platform" IN ('windows','linux','macos','android')),
  "architecture" VARCHAR(16) NOT NULL,
  "url" VARCHAR(2048) NOT NULL,
  "sha256" CHAR(64) NOT NULL CHECK ("sha256" ~ '^[0-9a-f]{64}$'),
  "bytes" BIGINT NOT NULL CHECK ("bytes" > 0 AND "bytes" <= 8589934592),
  "packageName" VARCHAR(160),
  "minApi" INTEGER,
  "state" "ReleaseState" NOT NULL DEFAULT 'draft',
  "createdAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
  "updatedAt" TIMESTAMP(3) NOT NULL,
  "publishedAt" TIMESTAMP(3),
  CONSTRAINT "Release_productId_fkey" FOREIGN KEY ("productId") REFERENCES "Product"("id") ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT "Release_target_check" CHECK (("platform" = 'android' AND "productId" = 'eleeveon.worlds' AND "architecture" IN ('arm64','armv7','x86_64') AND "packageName" IS NOT NULL AND "packageName" = 'com.eleeveon.worlds.zevotu' AND "minApi" IS NOT NULL AND "minApi" BETWEEN 26 AND 1000 AND "bytes" <= 2147483648) OR ("platform" <> 'android' AND "architecture" IN ('x86_64','arm64') AND "packageName" IS NULL AND "minApi" IS NULL)),
  CONSTRAINT "Release_published_check" CHECK ("state" <> 'published' OR "publishedAt" IS NOT NULL)
);
CREATE UNIQUE INDEX "Release_productId_version_platform_architecture_key" ON "Release"("productId","version","platform","architecture");
CREATE INDEX "Release_state_productId_idx" ON "Release"("state","productId");
