import { applyPatchUseCaseTests } from "./integration/ApplyPatchUseCase.test";
import { ITestCase, patchManifestValidatorTests } from "./unit/PatchManifestValidator.test";
import { patchPlanBuilderTests } from "./unit/PatchPlanBuilder.test";
import { sha256VerifierTests } from "./unit/Sha256Verifier.test";

const allTests: ITestCase[] = [
  ...patchManifestValidatorTests,
  ...sha256VerifierTests,
  ...patchPlanBuilderTests,
  ...applyPatchUseCaseTests,
];

const runAll = async (): Promise<void> => {
  let failed = 0;

  for (let i = 0; i < allTests.length; i += 1) {
    const testCase = allTests[i];
    try {
      await testCase.run();
      process.stdout.write(`PASS: ${testCase.name}\n`);
    } catch (err) {
      failed += 1;
      const msg = err instanceof Error ? err.stack || err.message : String(err);
      process.stderr.write(`FAIL: ${testCase.name}\n${msg}\n`);
    }
  }

  process.stdout.write(`\nTotal: ${allTests.length}, Passed: ${allTests.length - failed}, Failed: ${failed}\n`);
  if (failed > 0) {
    process.exit(1);
  }
};

runAll().catch((err) => {
  const msg = err instanceof Error ? err.stack || err.message : String(err);
  process.stderr.write(`FATAL: ${msg}\n`);
  process.exit(1);
});
