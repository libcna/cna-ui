#!/usr/bin/env node
// SPDX-License-Identifier: MIT
// Runs a page of CNAUI built for the web (build-web/examples/*.html) in headless Chromium, plays a script of user input from
// the standard input and takes pictures, as tools/run_in_window.sh does for native windows.
//
//   printf 'sleep 4\nclick 56 60\nsleep 0.5\nshot\n' | node tools/run_in_browser.js build-web/shots/buttons build-web/examples/button-label.html
//
// Pictures are <prefix>-1.png, <prefix>-2.png, ...; the page's console goes to the standard output. Commands, one per line:
//   sleep <seconds>          wait
//   click <x> <y>            click with the left button; x and y are in the canvas, in CSS pixels
//   move <x> <y>             move the pointer there
//   type <text>              type text with a US keyboard
//   press <text>             type text as a keyboard of another layout sends it (key events that carry the characters)
//   key <name>               press a key by its name: Enter, Tab, Escape, Backspace, ArrowDown, Control+A, ...
//   shot                     take a picture of the page
// Environment: SCALE=2 for a screen with two pixels to each CSS pixel, VIEWPORT=1024x768.
// Needs Node.js and Playwright with its Chromium (npm install playwright; npx playwright install chromium).
'use strict';
const fs = require('fs');
const http = require('http');
const path = require('path');
const { chromium } = require('playwright');

const [prefix, page] = process.argv.slice(2);
if (!prefix || !page) {
    console.error('usage: node tools/run_in_browser.js <picture prefix> <page.html> < script');
    process.exit(2);
}
const root = path.dirname(path.resolve(page));
const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm', '.data': 'application/octet-stream' };

// The page loads its .wasm and .data, which a browser does not take from file:// URLs.
const server = http.createServer((request, response) => {
    const file = path.join(root, decodeURIComponent(new URL(request.url, 'http://localhost').pathname));
    if (!file.startsWith(root) || !fs.existsSync(file) || !fs.statSync(file).isFile()) {
        response.writeHead(404);
        return response.end();
    }
    response.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
    fs.createReadStream(file).pipe(response);
});

(async () => {
    await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
    const [width, height] = (process.env.VIEWPORT || '1024x768').split('x').map(Number);
    // SwiftShader gives WebGL 2 without a GPU.
    const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
    const tab = await browser.newPage({ viewport: { width, height }, deviceScaleFactor: Number(process.env.SCALE || 1) });
    tab.on('console', message => console.log(`[${message.type()}] ${message.text()}`));
    tab.on('pageerror', error => console.log(`[pageerror] ${error.stack || error}`));
    await tab.goto(`http://127.0.0.1:${server.address().port}/${path.basename(page)}`);
    fs.mkdirSync(path.dirname(path.resolve(prefix)), { recursive: true });
    const canvas = async () => tab.evaluate(() => {
        const r = document.getElementById('canvas').getBoundingClientRect();
        return { x: r.x, y: r.y };
    });
    let shots = 0;
    const script = fs.readFileSync(0, 'utf8').split('\n');
    for (const line of script) {
        const [command, ...rest] = line.trim().split(' ');
        const text = line.trim().slice(command.length + 1);
        if (command === 'sleep')
            await tab.waitForTimeout(Number(rest[0]) * 1000);
        else if (command === 'click' || command === 'move') {
            const at = await canvas();
            const [x, y] = [at.x + Number(rest[0]), at.y + Number(rest[1])];
            if (command === 'click')
                await tab.mouse.click(x, y);
            else
                await tab.mouse.move(x, y, { steps: 5 });
        } else if (command === 'type')
            await tab.keyboard.type(text);
        else if (command === 'press') {
            const session = await tab.context().newCDPSession(tab);
            for (const character of text) {
                await session.send('Input.dispatchKeyEvent', { type: 'keyDown', key: character, text: character, unmodifiedText: character });
                await session.send('Input.dispatchKeyEvent', { type: 'keyUp', key: character });
            }
        } else if (command === 'key')
            await tab.keyboard.press(rest[0]);
        else if (command === 'shot') {
            const file = `${prefix}-${++shots}.png`;
            await tab.screenshot({ path: file });
            console.log(`shot ${file}`);
        } else if (command !== '')
            console.log(`unknown command: ${line}`);
    }
    await browser.close();
    server.close();
})().catch(error => {
    console.error(error);
    process.exit(1);
});
