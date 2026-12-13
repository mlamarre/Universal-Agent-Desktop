import { _electron } from "playwright-core";
import { fixture } from "./fixture.mjs";
import assert from "node:assert/strict";
import { mkdir } from "node:fs/promises";
import { join } from "node:path";
const f = await fixture();
let app, page;
const shots = process.argv[3] || process.env.SHOTS || "release/preview";
const binary = process.argv[2] || process.env.BINARY;
await mkdir(shots, { recursive: true });
const errors = [];
try {
  app = await _electron.launch({
    args: [
      ...(process.env.SMOKE_NO_SANDBOX ? ["--no-sandbox"] : []),
      "--disable-gpu",
      "--disable-dev-shm-usage",
      "--user-data-dir=" + join(f.home, "browser"),
      ...(!binary ? ["."] : []),
    ],
    executablePath: binary,
    env: f.env,
    timeout: 20000,
  });
  page = await app.firstWindow();
  page.setDefaultTimeout(20000);
  page.on("pageerror", (e) => errors.push(e.message));
  page.on("console", (msg) => {
    if (msg.type() === "error") console.error(msg.text());
  });
  const click = (name) => page.getByRole("button", { name, exact: true }).first().click();
  const shot = async (name) => {
    await page.waitForTimeout(360);
    await page.screenshot({ path: join(shots, name + ".png") });
  };
  await page.locator(".intro .whisper").waitFor();
  await shot("first-start");
  await page.keyboard.press("Control+,");
  await page.locator("input[type=number]").first().fill(String(f.port));
  await click("Discover");
  await page.getByText("studio-test", { exact: true }).first().waitFor();
  await page.keyboard.press("Escape");
  if (!process.env.UAD_DOC_TEST) {
  await shot("workspace");
  await click("Agents");
  await shot("agents");
  await click("Close panel");
  await page.keyboard.press("Control+k");
  await page.getByPlaceholder("Search sessions, folders and actions…").fill("prompt library");
  await page.getByPlaceholder("Search sessions, folders and actions…").press("Enter");
  await page.getByText("Save prompt").waitFor();
  await click("Close");
  await click("Memory");
  await click("Pin a note");
  await page.locator("dialog textarea").fill("Test project memory");
  await click("Save");
  await click("Close panel");
  }
  const input = page.getByRole("textbox", { name: "Message" });
  async function submit(text) {
    await input.fill(text);
    await input.press("Enter");
  }
  if(process.env.UAD_DOC_TEST){
    const picker=page.locator('input[type=file]').first();
    await picker.setInputFiles([join(process.cwd(),'release','sample.pdf'),join(process.cwd(),'release','sample.docx')]);
    const range=page.getByLabel('sample.pdf pages');
    await range.fill('2',{timeout:6000});
    await shot('documents');
    await submit('Read these files.');
    await page.getByText('Streaming',{exact:true}).first().waitFor();
    const request=JSON.stringify(f.requests.at(-1));
    assert.match(request,/UAD_TEXT_6942/);assert.match(request,/WORD_567/);assert.doesNotMatch(request,/IGNORE_PAGE_ONE/);
    assert.deepEqual(errors,[]);console.log('PDF page selection + DOCX reached local fixture');
  } else {
  await input.fill("/chat");
  await input.press("Enter");
  await page.getByRole("button", { name: "Chat", exact: true }).waitFor();
  await input.fill("/plan");
  await input.press("Enter");
  await click('Supervisor');
  await page.locator('dialog').getByRole('button', { name: /studio-wise/ }).click();
  await page.locator('.top [aria-label="Supervisor"][aria-pressed="true"]').waitFor();
  await click('Supervisor');
  await click('Turn off Supervisor');
  await submit("Explain how this project is structured.");
  await page.getByText("Streaming", { exact: true }).first().waitFor();
  await click("Plan");
  await page.locator("dialog").getByRole("button", { name: /^Code/ }).click();
  await click("Full access");
  await submit("write test");
  await page.getByText("Allow write?").waitFor();
  await shot("approval");
  await click("Deny");
  await page.getByText("Streaming", { exact: true }).nth(1).waitFor();
  const activity = page.locator('.turnTools > summary');
  await activity.click();
  await page.locator('.turnTools .tool').waitFor();
  await activity.click();
  await page.locator('.actions time').nth(1).waitFor();
  await click('Widen conversation');
  await input.fill('Long draft\n'.repeat(18));
  assert.ok((await input.boundingBox()).height < 100);
  await shot('conversation');
  await input.fill('');
  await click('Standard conversation width');
  await click('Changes and project panel');
  await page.locator('.inspector .timeline').waitFor();
  await shot('overview');
  await page.locator('.inspector header button[title="Artifacts"]').click();
  await shot('artifacts');
  await click('Close panel');
  await page.keyboard.press("Control+k");
  await page.getByPlaceholder("Search sessions, folders and actions…").fill("const pi = Math.PI");
  await page
    .locator("dialog")
    .getByText("Explain how this project is structured.", { exact: false })
    .waitFor();
  await page.keyboard.press("Escape");
  await click("Session options");
  await page.getByText("Branch session").click();
  await page.locator(".top .title").filter({ hasText: "Branch" }).waitFor();
  await page.keyboard.press("Control+,");
  await click("Appearance");
  await click("dark");
  await click("Done");
  await page.keyboard.press("Control+n");
  await shot("dark");
  await app.evaluate(({ BrowserWindow }) => BrowserWindow.getAllWindows()[0].setSize(900, 680));
  await shot("compact");
  const draft = "/supergoal supergoal cycle test";
  const before = f.requests.length;
  await submit(draft);
  const goal = page.getByRole("textbox", { name: "Goal", exact: true });
  await goal.waitFor();
  assert.equal(await goal.inputValue(), "supergoal cycle test");
  await shot("supergoal");
  await click("Cancel");
  assert.equal(await input.inputValue(), draft);
  await input.press("Enter");
  await click("Start supergoal");
  const strip = page.locator(".supergoal");
  await strip.filter({ hasText: "local test" }).waitFor();
  assert.equal(f.requests.length, before + 1);
  await page.locator('.thread .roundRules').first().waitFor();
  await click("Pause supergoal");
  await strip.filter({ hasText: "Paused" }).waitFor();
  await click('Supergoal history');
  await click('Edit goal');
  await page.getByLabel('Updated goal').fill('supergoal cycle test revised');
  await click('Save goal');
  await click('Close');
  await click("Resume supergoal");
  await strip.filter({ hasText: "Done · local test finished" }).waitFor();
  assert.equal(f.requests.length, before + 2);
  assert.match(JSON.stringify(f.requests.at(-1)), /Round one/);
  await strip.locator(".what").click();
  await page.locator(".roundRules").nth(1).waitFor();
  assert.equal(await page.locator(".roundRules[open]").count(), 0);
  await shot("supergoal-done");
  assert.equal((await page.locator(".top .title").innerText()).trim(), "supergoal cycle test");
  await page.locator(".roundRules summary").last().click();
  await page.locator(".roundRules[open]").waitFor({ timeout: 2500 });
  await page.locator(".roundRules summary").last().press("Enter");
  await click("End supergoal");
  await strip.waitFor({ state: "detached" });
  assert.match(JSON.stringify(f.requests[0]), /Test project memory/);
  await page.keyboard.press('Control+n');
  const png = Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII=', 'base64');
  await page.locator('input[type=file]').first().setInputFiles(Array.from({length:8}, (_,i) => ({ name:`sample-${i}.png`, mimeType:'image/png', buffer:png })));
  await page.locator('.files img').nth(7).waitFor();
  await submit('Compare these images');
  await page.locator('.actions time').first().waitFor();
  assert.equal(f.requests.at(-1).messages.at(-1).content.filter(b => b.type === 'image_url').length,8);
  await page.locator('.pictures img').first().dblclick();
  await page.locator('.imageViewer[open]').waitFor();
  await page.keyboard.press('Escape');
  await page.locator('.imageViewer').waitFor({state:'detached'});
  assert.deepEqual(errors, []);
  console.log("Electron smoke passed:", f.requests.length, "requests, screenshots in", shots);
  if (process.argv.includes("--check-wsl")) {
    const data = await page.evaluate(async () => {
      const init = await window.desktop.call("connect", { backend: "wsl" });
      const sessions = await window.desktop.call("list");
      return {
        wsl: init.wsl,
        version: init.version,
        agents: init.agents,
        preferred: init.preferred,
        available: init.models.some((m) => m.key === init.preferred),
        count: sessions.length,
      };
    });
    assert.ok(data.wsl);
    console.log("WSL bridge:", data);
  }
  }
} catch (e) {
  if (page && !process.argv.includes("--check-wsl")) {
    await page.screenshot({ path: join(shots, "failed.png") }).catch(() => {});
    console.error(
      (
        await page
          .locator("body")
          .innerText()
          .catch(() => "")
      ).slice(-1100),
      errors,
    );
  }
  throw e;
} finally {
  await app?.close();
  await f.close();
}
