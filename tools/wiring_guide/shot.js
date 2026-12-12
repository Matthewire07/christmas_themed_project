const { chromium } = require('playwright');
const fs = require('fs');
(async () => {
  const b = await chromium.launch();
  const p = await b.newPage({ viewport: { width: 1600, height: 1360 }, deviceScaleFactor: 1 });
  for (let i = 0; i <= 8; i++) {
    await p.setContent(`<html><body style="margin:0">${fs.readFileSync(`step${i}.svg`, 'utf8')}</body></html>`);
    await p.screenshot({ path: `step${i}.png`, clip: { x: 0, y: 0, width: 1600, height: 1360 } });
  }
  await b.close();
})();
