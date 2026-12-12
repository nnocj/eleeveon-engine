CREATE TABLE "Entitlement" (
 "accountId" UUID NOT NULL REFERENCES "Account"("id") ON DELETE RESTRICT ON UPDATE CASCADE,
 "productId" VARCHAR(160) NOT NULL REFERENCES "Product"("id") ON DELETE RESTRICT ON UPDATE CASCADE,
 "grantedAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
 "revokedAt" TIMESTAMP(3),
 PRIMARY KEY ("accountId", "productId")
);
CREATE TABLE "Device" (
 "accountId" UUID NOT NULL REFERENCES "Account"("id") ON DELETE RESTRICT ON UPDATE CASCADE,
 "installationId" UUID NOT NULL,
 "platform" VARCHAR(16) NOT NULL CHECK ("platform" IN ('windows','linux','macos','android')),
 "createdAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
 "lastIssuedAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
 "revokedAt" TIMESTAMP(3),
 PRIMARY KEY ("accountId", "installationId")
);
CREATE TABLE "Activation" (
 "accountId" UUID NOT NULL,
 "installationId" UUID NOT NULL,
 "productId" VARCHAR(160) NOT NULL REFERENCES "Product"("id") ON DELETE RESTRICT ON UPDATE CASCADE,
 "firstIssuedAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
 "lastIssuedAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
 PRIMARY KEY ("accountId", "installationId", "productId"),
 FOREIGN KEY ("accountId", "installationId") REFERENCES "Device"("accountId", "installationId") ON DELETE RESTRICT ON UPDATE CASCADE
);
