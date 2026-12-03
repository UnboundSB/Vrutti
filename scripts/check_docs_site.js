// Checks the shape of the site: the tags are closed, the links that are
// inside the site point at a file that exists, and the pictures and the
// styles are found.
//
// Usage:
//   node scripts/check_docs_site.js

'use strict';

const fs = require('fs');
const path = require('path');

const root = path.resolve(__dirname, '..', 'docs');
const failures = [];
let checks = 0;

function check(ok, what) {
    checks++;
    if (!ok) failures.push(what);
}

function read(relative) {
    return fs.readFileSync(path.join(root, relative), 'utf8');
}

// -----------------------------------------------------------------------------
// The tags.
// -----------------------------------------------------------------------------

const VOID = new Set(['area', 'base', 'br', 'col', 'embed', 'hr', 'img', 'input',
    'link', 'meta', 'param', 'source', 'track', 'wbr']);

function checkTags(html, name) {
    const stack = [];
    const re = /<\/?([a-zA-Z][a-zA-Z0-9-]*)([^>]*?)(\/?)>/g;
    let match;
    while ((match = re.exec(html)) !== null) {
        const tag = match[1].toLowerCase();
        if (VOID.has(tag) || match[3] === '/') continue;
        if (match[0].startsWith('</')) {
            const open = stack.pop();
            check(open === tag, `${name}: </${tag}> closes <${open || 'nothing'}>`);
        } else {
            stack.push(tag);
        }
    }
    check(stack.length === 0, `${name}: ${stack.length} tag(s) left open: ${stack.join(', ')}`);
}

// -----------------------------------------------------------------------------
// The links.
// -----------------------------------------------------------------------------

function checkLinks(html, name, fromDir) {
    const re = /href="([^"]+)"/g;
    let match;
    while ((match = re.exec(html)) !== null) {
        const href = match[1];
        if (/^(https?:|mailto:|#|data:)/.test(href)) continue;
        const clean = href.split('#')[0].split('?')[0];
        if (!clean) continue;
        const target = path.resolve(fromDir, clean);
        // Jekyll turns a markdown file with a frame into a page of html.
        const sibling = target.replace(/\.html$/, '.md');
        const exists = fs.existsSync(target) || fs.existsSync(sibling);
        check(exists, `${name}: the link "${href}" points at nothing`);
    }
}

// -----------------------------------------------------------------------------
// The files.
// -----------------------------------------------------------------------------

const pages = ['index.html', '_layouts/doc.html'];
for (const page of pages) {
    const html = read(page);
    checkTags(html, page);
    // The frame is put into the pages of the site, so its links are read
    // from the root of the site and not from the folder of the frame.
    const from = page.startsWith('_') ? root : path.dirname(path.join(root, page));
    checkLinks(html, page, from);
}

// The anchors of the home page have to exist.
const home = read('index.html');
const ids = new Set();
const idRe = /id="([^"]+)"/g;
let idMatch;
while ((idMatch = idRe.exec(home)) !== null) ids.add(idMatch[1]);

const anchorRe = /href="#([^"]+)"/g;
let anchorMatch;
while ((anchorMatch = anchorRe.exec(home)) !== null) {
    check(ids.has(anchorMatch[1]), `index.html: the anchor #${anchorMatch[1]} has no target`);
}

// The style and the script of the site have to be there, and have to be the
// ones the page asks for.
check(/assets\/site\.css/.test(home), 'index.html: the style of the site is not linked');
check(/assets\/site\.js/.test(home), 'index.html: the script of the site is not linked');
check(fs.existsSync(path.join(root, 'assets', 'site.css')), 'assets/site.css is missing');
check(fs.existsSync(path.join(root, 'assets', 'site.js')), 'assets/site.js is missing');

// Nothing may be loaded from a place that is not this repository.
const external = /<(?:script|link|img)[^>]+(?:src|href)="https?:\/\/(?!raw\.githubusercontent\.com)[^"]+"/g;
check(!external.test(home), 'index.html: something is loaded from outside the repository');

// The page may not carry the liquid of the templates.
check(!/\{\{|\{%/.test(home), 'index.html: the liquid of the templates is in the page');
check(!/\{\{|\{%/.test(read('assets/site.css')), 'assets/site.css: the liquid of the templates is in the style');
check(!/\{\{|\{%/.test(read('assets/site.js')), 'assets/site.js: the liquid of the templates is in the script');

// Every document that the site links has to have the frame of the documents.
const layout = read('_layouts/doc.html');
for (const doc of ['VERIFICATION', 'HANDOFF', 'BACKEND_HARDENING', 'EXTENSION_COMPATIBILITY',
    'component-model', 'DOCKER']) {
    const text = read(`${doc}.md`);
    check(/^---\nlayout: doc\n/.test(text), `docs/${doc}.md: it has no frame of its own`);
    check(home.indexOf(`href="${doc}.html"`) !== -1, `index.html: the document ${doc} is not linked`);
    check(layout.indexOf('{{ content }}') !== -1, '_layouts/doc.html: the content of the document is not put in');
}

// -----------------------------------------------------------------------------
// The report.
// -----------------------------------------------------------------------------

if (failures.length) {
    for (const failure of failures) console.error(`[site] FAIL ${failure}`);
    console.error(`[site] ${failures.length} of ${checks} checks failed`);
    process.exit(1);
}

console.log(`[site] OK: ${checks} checks, the site is whole`);
