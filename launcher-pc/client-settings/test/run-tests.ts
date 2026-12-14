import { clientRuntimeIniStoreTests } from "./integration/ClientRuntimeIniStore.test";
import { ITestCase, resolutionPresetsTests } from "./unit/ResolutionPresets.test";
import { runtimeIniDocumentTests } from "./unit/RuntimeIniDocument.test";

const allTests: ITestCase[] = [...resolutionPresetsTests, ...runtimeIniDocumentTests, ...clientRuntimeIniStoreTests];

const runAll = async (): Promise<void> => {
  let failed = 0;
  for (const testCase of allTests) {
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
