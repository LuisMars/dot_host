// SPDX-License-Identifier: GPL-3.0-or-later
'use strict';
const byId = id => document.getElementById(id);
const hint = byId('hint').textContent;
let timeout;
let pending = false;

async function update() {
  clearTimeout(timeout);
  if (document.hidden || pending) return;
  pending = true;
  const controller = new AbortController();
  const deadline = setTimeout(() => controller.abort(), 3500);
  try {
    const response = await fetch('/api/status', {cache: 'no-store', signal: controller.signal});
    if (!response.ok) throw Error();
    const {value, uptime} = await response.json();
    if (!Number.isInteger(value) || !Number.isInteger(uptime)) throw Error();
    const part = n => String(n).padStart(2, '0');
    byId('value').textContent = value;
    byId('uptime').textContent = [Math.floor(uptime/3600), Math.floor(uptime/60)%60, uptime%60].map(part).join(':');
    byId('hint').textContent = hint;
    byId('state').textContent = 'Connected';
    document.body.classList.remove('offline');
  } catch {
    byId('state').textContent = 'Disconnected';
    byId('value').textContent = byId('uptime').textContent = '—';
    byId('hint').textContent = 'Check Wi-Fi and the address on your Dot. Retrying automatically.';
    document.body.classList.add('offline');
  } finally {
    clearTimeout(deadline);
    pending = false;
    if (!document.hidden)
      timeout = setTimeout(update, document.body.classList.contains('offline') ? 3000 : 750);
  }
}
document.addEventListener('visibilitychange', update);
update();
