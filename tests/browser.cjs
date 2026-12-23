// SPDX-License-Identifier: GPL-3.0-or-later
const {chromium} = require('playwright');
const assert = require('node:assert/strict');

(async () => {
    const browser = await chromium.launch({executablePath:process.env.CHROME});
    try {
        for (const width of [320,390,800]) {
            const page = await browser.newPage({viewport:{width,height:800}});
            const errors = [];
            page.on('pageerror', e => errors.push(e.message));
            page.setDefaultTimeout(7500);
            await page.goto('http://127.0.0.1:8766/');
            await page.getByText('Connected',{exact:true}).waitFor();
            const first = await page.textContent('#value');
            await page.waitForFunction(v=>document.querySelector('#value').textContent!==v, first);
            assert.equal(Number(await page.textContent('#value')),Number(first)+1);
            await page.screenshot({path:'build-sim/browser-'+width+'.png'});
            const visibility = hidden => page.evaluate(hidden => {
                Object.defineProperty(document,'hidden',{value:hidden,configurable:true});
                document.dispatchEvent(new Event('visibilitychange'));
            },hidden);
            await visibility(true);
            const paused = await page.textContent('#uptime');
            await page.waitForTimeout(1200);
            assert.equal(await page.textContent('#uptime'),paused);
            await visibility(false);
            await page.waitForFunction(t=>document.querySelector('#uptime').textContent!==t,paused);
            await page.context().setOffline(true);
            await page.getByText('Disconnected',{exact:true}).waitFor();
            await page.context().setOffline(false);
            await page.getByText('Connected',{exact:true}).waitFor();
            await page.evaluate(()=>document.querySelector('#value').textContent='999999');
            assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
            assert.deepEqual(errors,[]);
            await page.close();
            console.log(width+' px: page load, counter change, tab resume, loss and recovery passed');
        }
    } finally { await browser.close(); }
})().catch(err=>{console.error(err);process.exitCode=1;});
