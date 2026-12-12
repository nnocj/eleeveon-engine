CREATE TABLE "Account" (
  "id" UUID NOT NULL PRIMARY KEY,
  "issuer" VARCHAR(512) NOT NULL,
  "subject" VARCHAR(255) NOT NULL,
  "createdAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP,
  "updatedAt" TIMESTAMP(3) NOT NULL
);
CREATE UNIQUE INDEX "Account_issuer_subject_key" ON "Account"("issuer", "subject");
