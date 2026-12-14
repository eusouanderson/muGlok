/**
 * Minimal INI document that preserves unknown sections, keys, comments and the
 * original line order. Only the keys explicitly set are rewritten, so values the
 * launcher does not manage (ProtocolProfile, ConnectServerHost, ...) survive.
 */

interface IIniLine {
  raw: string;
  section: string;
  key?: string;
}

const SECTION_PATTERN = /^\s*\[([^\]]+)\]\s*$/;

export class RuntimeIniDocument {
  public static parse(content: string): RuntimeIniDocument {
    const doc = new RuntimeIniDocument();
    const normalized = content.replace(/^\uFEFF/, "");
    if (normalized.length === 0) {
      return doc;
    }
    const lines = normalized.split(/\r?\n/);
    if (lines.length > 0 && lines[lines.length - 1] === "") {
      lines.pop();
    }

    let currentSection = "";
    for (const raw of lines) {
      const sectionMatch = SECTION_PATTERN.exec(raw);
      if (sectionMatch) {
        currentSection = sectionMatch[1].trim();
        doc.lines.push({ raw, section: currentSection });
        continue;
      }

      const trimmed = raw.trim();
      const equals = raw.indexOf("=");
      if (trimmed.length === 0 || trimmed.startsWith(";") || trimmed.startsWith("#") || equals < 0) {
        doc.lines.push({ raw, section: currentSection });
        continue;
      }

      doc.lines.push({ key: raw.slice(0, equals).trim(), raw, section: currentSection });
    }
    return doc;
  }

  private readonly lines: IIniLine[] = [];

  public get(section: string, key: string): string | undefined {
    const line = this.findLine(section, key);
    if (!line) {
      return undefined;
    }
    const equals = line.raw.indexOf("=");
    return line.raw.slice(equals + 1).trim();
  }

  public set(section: string, key: string, value: string): void {
    const sanitized = value.replace(/[\r\n]/g, "");
    const existing = this.findLine(section, key);
    if (existing) {
      existing.raw = `${existing.key}=${sanitized}`;
      return;
    }

    const newLine: IIniLine = { key, raw: `${key}=${sanitized}`, section };
    const sectionIndex = this.lines.findIndex(
      (line) => line.key === undefined && line.section.toLowerCase() === section.toLowerCase() && SECTION_PATTERN.test(line.raw),
    );

    if (sectionIndex < 0) {
      this.lines.push({ raw: `[${section}]`, section });
      this.lines.push(newLine);
      return;
    }

    let insertAt = sectionIndex + 1;
    while (insertAt < this.lines.length && !SECTION_PATTERN.test(this.lines[insertAt].raw)) {
      insertAt += 1;
    }
    while (insertAt > sectionIndex + 1 && this.lines[insertAt - 1].raw.trim().length === 0) {
      insertAt -= 1;
    }
    this.lines.splice(insertAt, 0, newLine);
  }

  public serialize(): string {
    return `${this.lines.map((line) => line.raw).join("\r\n")}\r\n`;
  }

  private findLine(section: string, key: string): IIniLine | undefined {
    const wantedSection = section.toLowerCase();
    const wantedKey = key.toLowerCase();
    return this.lines.find(
      (line) =>
        line.key !== undefined && line.section.toLowerCase() === wantedSection && line.key.toLowerCase() === wantedKey,
    );
  }
}
