import * as assert from "assert";
import { RuntimeIniDocument } from "../../src/domain/RuntimeIniDocument";
import { ITestCase } from "./ResolutionPresets.test";

export const runtimeIniDocumentTests: ITestCase[] = [
  {
    name: "RuntimeIniDocument updates existing keys and preserves unknown keys/comments/order",
    run: () => {
      const doc = RuntimeIniDocument.parse(
        "; MuGlok runtime\r\n[Runtime]\r\nProtocolProfile=openmu_s6\r\nWindowMode=1\r\nResolution=2\r\nLanguage=Eng\r\n",
      );
      doc.set("Runtime", "Resolution", "8");
      doc.set("runtime", "windowmode", "0");
      const out = doc.serialize();
      assert.strictEqual(
        out,
        "; MuGlok runtime\r\n[Runtime]\r\nProtocolProfile=openmu_s6\r\nWindowMode=0\r\nResolution=8\r\nLanguage=Eng\r\n",
      );
    },
  },
  {
    name: "RuntimeIniDocument appends new keys inside the right section and creates missing sections",
    run: () => {
      const doc = RuntimeIniDocument.parse("[Runtime]\nResolution=1\n\n[Other]\nA=1\n");
      doc.set("Runtime", "SoundOnOff", "1");
      doc.set("Display", "Foo", "bar");
      assert.strictEqual(
        doc.serialize(),
        "[Runtime]\r\nResolution=1\r\nSoundOnOff=1\r\n\r\n[Other]\r\nA=1\r\n[Display]\r\nFoo=bar\r\n",
      );
      assert.strictEqual(doc.get("RUNTIME", "soundonoff"), "1");
    },
  },
  {
    name: "RuntimeIniDocument handles empty input, BOM and strips newlines from values",
    run: () => {
      const empty = RuntimeIniDocument.parse("");
      empty.set("Runtime", "Resolution", "3");
      assert.strictEqual(empty.serialize(), "[Runtime]\r\nResolution=3\r\n");

      const bom = RuntimeIniDocument.parse("\uFEFF[Runtime]\nResolution=4\n");
      assert.strictEqual(bom.get("Runtime", "Resolution"), "4");

      bom.set("Runtime", "LangSelection", "Por\r\nInjected=1");
      assert.strictEqual(bom.get("Runtime", "LangSelection"), "PorInjected=1");
      assert.strictEqual(bom.get("Runtime", "Injected"), undefined);
    },
  },
];
