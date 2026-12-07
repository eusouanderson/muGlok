import * as assert from "assert";
import * as fs from "fs";
import * as path from "path";
import { ServerCatalogValidator } from "../../src/domain/ServerCatalogValidator";

export interface ITestCase {
  name: string;
  run: () => Promise<void> | void;
}

export const serverCatalogValidatorTests: ITestCase[] = [
  {
    name: "ServerCatalogValidator accepts valid fixture catalog",
    run: () => {
      const fixturePath = path.resolve(
        __dirname,
        "../../../../server-directory/test/fixtures/sample-catalog.json",
      );
      const raw: unknown = JSON.parse(fs.readFileSync(fixturePath, "utf8"));
      const validator = new ServerCatalogValidator();
      const catalog = validator.validate(raw);
      assert.strictEqual(catalog.defaultServerId, "muglok-local");
      assert.strictEqual(catalog.servers.length, 1);
      assert.strictEqual(catalog.news.length, 1);
    },
  },
  {
    name: "ServerCatalogValidator rejects invalid connectPort (0 or 70000)",
    run: () => {
      const validator = new ServerCatalogValidator();
      assert.throws(() => {
        validator.validate({
          servers: [{ id: "s1", name: "S1", connectHost: "127.0.0.1", connectPort: 0 }],
        });
      }, /connectPort/);

      assert.throws(() => {
        validator.validate({
          servers: [{ id: "s1", name: "S1", connectHost: "127.0.0.1", connectPort: 70000 }],
        });
      }, /connectPort/);
    },
  },
  {
    name: "ServerCatalogValidator rejects duplicate server ids",
    run: () => {
      const validator = new ServerCatalogValidator();
      assert.throws(() => {
        validator.validate({
          servers: [
            { id: "main", name: "Main 1", connectHost: "127.0.0.1", connectPort: 44405 },
            { id: "MAIN", name: "Main 2", connectHost: "127.0.0.1", connectPort: 44406 },
          ],
        });
      }, /duplicate server id/);
    },
  },
  {
    name: "ServerCatalogValidator rejects non-http manifestUrl and missing defaultServerId",
    run: () => {
      const validator = new ServerCatalogValidator();
      assert.throws(() => {
        validator.validate({
          servers: [
            {
              id: "s1",
              name: "S1",
              connectHost: "127.0.0.1",
              connectPort: 44405,
              manifestUrl: "file:///tmp/manifest.json",
            },
          ],
        });
      }, /http/);

      assert.throws(() => {
        validator.validate({
          defaultServerId: "missing",
          servers: [{ id: "s1", name: "S1", connectHost: "127.0.0.1", connectPort: 44405 }],
        });
      }, /defaultServerId/);
    },
  },
];
