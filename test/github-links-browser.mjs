import { build } from "esbuild";
import { chromium } from "playwright-core";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const url = "https://github.com/BICLab/SpikingBrain2.0";
const bundle = await build({
  stdin: {
    resolveDir: process.cwd(),
    loader: "jsx",
    contents: `
import {createRoot} from 'react-dom/client';
import {UserText,Rich} from './ui/components.jsx';
const link=${JSON.stringify(url)};
createRoot(document.querySelector('main')).render(
  <div className="thread">
    <article className="user">
      <div className="bubble"><UserText text={'Look: ['+link+']('+link+'), '+link+'. [Repo]('+link+') '+link+'/tree/main/'+'a'.repeat(130)+' https://github.com.example.org/x/y '+String.fromCharCode(96)+link+String.fromCharCode(96)} /></div>
    </article>
    <article className="assistant">
      <Rich text={link+' [paper]('+link+')'} />
    </article>
  </div>
);`,
  },
  jsx: "automatic",
  loader: { ".css": "empty" },
  bundle: true,
  write: false,
});

const browser = await chromium.launch({
  headless: true,
  executablePath: process.env.CHROMIUM_PATH,
});
try {
  const p = await browser.newPage({ viewport: { width: 340, height: 660 } });
  await p.setContent("<main></main>");
  for (const css of ["ui/style.css", "ui/finish.css", "ui/github-links.css"]) {
    await p.addStyleTag({ content: await readFile(css, "utf8") });
  }
  await p.evaluate(() => {
    window.actions = [];
    window.desktop = {
      call: async (name, data) => window.actions.push([name, data.url]),
    };
    window.addEventListener("pi:browse", (e) =>
      window.actions.push(["browse", e.detail]),
    );
  });
  await p.addScriptTag({ content: bundle.outputFiles[0].text });
  await p.waitForSelector(".githubLink", { timeout: 3000 });
  assert.deepEqual(await p.locator(".bubble a").allTextContents(), [
    "BICLab/SpikingBrain2.0",
    "BICLab/SpikingBrain2.0",
    "Repo",
    "BICLab/SpikingBrain2.0/tree/main/" + "a".repeat(130),
  ]);
  assert.deepEqual(await p.locator(".markdown a").allTextContents(), [
    "BICLab/SpikingBrain2.0",
    "paper",
  ]);
  assert.equal(await p.locator(".githubLink a svg:first-child").count(), 6);
  assert.equal(
    await p.evaluate(() => document.documentElement.scrollWidth <= innerWidth),
    true,
    "page should not overflow horizontally",
  );
  assert.equal(
    await p.evaluate(() => {
      const b = document.querySelector(".bubble");
      return b.scrollWidth <= b.clientWidth + 1;
    }),
    true,
    "user bubble should not overflow horizontally",
  );
  // Standalone .bubble (outside .thread article) also wraps long unlinked text.
  assert.equal(
    await p.evaluate(() => {
      const b = document.createElement("div");
      b.className = "bubble";
      b.textContent = "`https://github.com/BICLab/SpikingBrain2.0`";
      document.body.appendChild(b);
      const ok = b.scrollWidth <= b.clientWidth + 1;
      b.remove();
      return ok;
    }),
    true,
    "standalone bubble should wrap long tokens",
  );
  await p.locator(".githubLink a").first().click();
  await p.locator(".githubLink button").first().click();
  assert.deepEqual(await p.evaluate(() => window.actions), [
    ["link", url],
    ["browse", url],
  ]);
  console.log(
    "PASS GitHub links, labels, host checks, code, wrap and both click targets",
  );
} finally {
  await browser.close();
}
