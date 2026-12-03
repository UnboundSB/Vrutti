// -----------------------------------------------------------------------------
// The safety of the page of the editor.
//
// The page is not a trusted caller, and the words that it draws are not
// trusted either: the icons of the extensions are files that an extension
// wrote, and a picture may carry a program.
//
// The test says two things:
//
//   * the cleaning of a picture holds against the pictures that are made to
//     break it -- a script, a handler of an event, a link, a page of its
//     own, a name that reaches outside of the picture,
//   * the rules of the page are written down in the source of the page: the
//     page of an extension does not share the origin of the editor, and
//     every picture that is drawn is cleaned.
//
// Usage:
//   node scripts/test_page_safety.js
// -----------------------------------------------------------------------------

'use strict';

const path = require('path');
const fs = require('fs');

const REPO_ROOT = path.resolve(__dirname, '..');
const PAGE_ROOT = path.join(REPO_ROOT, 'src', 'ui', 'frontend', 'src');

const { sanitizeSvg, isSafeSvgValue } = require(
    path.join(PAGE_ROOT, 'core', 'safe-svg.ts')
);
const { sanitizeCss } = require(
    path.join(PAGE_ROOT, 'core', 'safe-css.ts')
);

let failures = 0;
let checks = 0;

function check(condition, what) {
    ++checks;
    if (condition) {
        console.log(`  [PASS] ${what}`);
    } else {
        console.error(`  [FAIL] ${what}`);
        ++failures;
    }
}

// Every file of the page, one folder deep.
function pageFiles() {
    const found = [];
    const walk = (folder) => {
        for (const entry of fs.readdirSync(folder, { withFileTypes: true })) {
            const full = path.join(folder, entry.name);
            if (entry.isDirectory()) {
                walk(full);
            } else if (entry.name.endsWith('.ts')) {
                found.push(full);
            }
        }
    };
    walk(PAGE_ROOT);
    return found;
}

console.log('[test_page_safety] The safety of the page of the editor.\n');

// --- the cleaning of a picture -------------------------------------------------
console.log('-- the cleaning of a picture');
{
    // A picture that is a picture is kept.
    const plain = sanitizeSvg('<svg viewBox="0 0 16 16"><path d="M1 3h14v10H1V3z" fill="currentColor"/></svg>');
    check(plain.includes('<path') && plain.includes('d="M1 3h14v10H1V3z"'),
          'a picture that is a picture is kept');

    // A script is thrown away.
    const script = sanitizeSvg('<svg><script>alert(1)</script><path d="M0 0"/></svg>');
    check(!script.includes('script'), 'a script is thrown away');
    check(!script.includes('alert'), 'the text of a script is thrown away');
    check(script.includes('<path'), 'the shapes beside a script are kept');

    // A handler of an event is thrown away.
    const handler = sanitizeSvg('<svg><path d="M0 0" onload="alert(1)"/><rect x="1" onclick="x()"/></svg>');
    check(!handler.includes('onload'), 'a handler of an event is thrown away');
    check(!handler.includes('onclick'), 'every handler of an event is thrown away');
    check(handler.includes('<path'), 'the shape that held a handler is kept');

    // A link is thrown away.
    const link = sanitizeSvg('<svg><a href="javascript:alert(1)"><path d="M0 0"/></a></svg>');
    check(!link.includes('javascript'), 'a link to a program is thrown away');
    check(!link.includes('<a'), 'the element of the link is thrown away');

    // A name that reaches outside of the picture is thrown away.
    const outside = sanitizeSvg('<svg><path fill="url(https://example.com/x)" d="M0 0"/></svg>');
    check(!outside.includes('example.com'), 'a name that reaches outside is thrown away');
    check(sanitizeSvg('<svg><path fill="url(#paint)" d="M0 0"/></svg>').includes('url(#paint)'),
          'a name that reaches inside the picture is kept');

    // A page of its own, a picture of its own and a style of its own are
    // thrown away.
    const foreign = sanitizeSvg('<svg><foreignObject><body onload="x()">hi</body></foreignObject><image href="http://x/y.png"/><style>*{}</style><path d="M0 0"/></svg>');
    check(!foreign.includes('foreignObject'), 'a page of its own is thrown away');
    check(!foreign.includes('<image'), 'a picture of its own is thrown away');
    check(!foreign.includes('<style'), 'a style of its own is thrown away');
    check(foreign.includes('<path'), 'the shapes beside them are kept');

    // A picture that is not a picture is not drawn.
    check(sanitizeSvg('<script>alert(1)</script>').trim() === '',
          'a picture that is not a picture is not drawn');
    check(sanitizeSvg('not a picture at all') === '',
          'a text that is not a picture is not drawn');
    check(sanitizeSvg('') === '', 'nothing is not a picture');

    // The answer is put together again: a name that tries to end the name of
    // another one cannot do it.
    const broken = sanitizeSvg('<svg><path d="M0 0" fill="red" onload="alert(1)"/></svg>');
    check(!broken.includes('onload'), 'a name that tries to end another name is thrown away');

    // The rules of the names, one by one.
    check(isSafeSvgValue('fill', 'currentColor'), 'a colour is a safe name');
    check(isSafeSvgValue('d', 'M10 10 L20 20'), 'a path is a safe name');
    check(!isSafeSvgValue('d', 'M10 10 L20 20" onload="x'), 'a path with a name in it is not safe');
    check(!isSafeSvgValue('fill', 'url(http://x/y)'), 'a name that reaches out is not safe');
    check(!isSafeSvgValue('fill', 'javascript:alert(1)'), 'a name that is a program is not safe');
    check(!isSafeSvgValue('fill', 'expression(alert(1))'), 'a name that is an expression is not safe');
    check(!isSafeSvgValue('fill', 'data:text/html,<script>'), 'a name that carries a page is not safe');
}

// --- the cleaning of a style --------------------------------------------------
console.log('\n-- the cleaning of a style');
{
    // A style that is a style is kept.
    const plain = sanitizeCss('.vrutti-app { color: red; }');
    check(plain.includes('.vrutti-app') && plain.includes('color: red'),
          'a style that is a style is kept');

    // A picture that is asked for from the outside is thrown away.
    const outward = sanitizeCss('.x { background: url(https://evil.example/x.png); }');
    check(!outward.includes('evil.example'), 'a picture from the outside is thrown away');

    // A picture that is inside the page itself is kept.
    check(sanitizeCss('.x { background: url(data:image/png;base64,AAA); }').includes('data:image/png'),
          'a picture that is inside the page is kept');

    // An import is thrown away.
    const imported = sanitizeCss('@import url(https://evil.example/x.css); .x { color: red; }');
    check(!imported.includes('@import'), 'an import is thrown away');
    check(imported.includes('color: red'), 'the rules beside an import are kept');

    // A program that is written in a name is thrown away.
    check(!sanitizeCss('.x { width: expression(alert(1)); }').includes('expression'),
          'a program in a name is thrown away');
    check(!sanitizeCss('.x { behavior: url(x.htc); }').includes('behavior'),
          'a behaviour of an old program is thrown away');

    // A name that hides behind an escape is read out before it is judged.
    const hidden = sanitizeCss('.x { background: u\\72l(https://evil.example/x.png); }');
    check(!hidden.includes('evil.example'), 'a name that hides behind an escape is thrown away');

    // A style that is not a style is not drawn.
    check(sanitizeCss('') === '', 'nothing is not a style');
    check(sanitizeCss(null) === '', 'nothing at all is not a style');
}

// --- the rules of the page -----------------------------------------------------
console.log('\n-- the rules of the page');
{
    const files = pageFiles();
    check(files.length > 10, 'the files of the page are there');

    const webview = fs.readFileSync(path.join(PAGE_ROOT, 'components', 'vrutti-webview.ts'), 'utf8');
    check(webview.includes('sandbox="allow-scripts'), 'the page of an extension is in a sandbox');
    const sandbox = /sandbox="([^"]*)"/.exec(webview);
    check(!!sandbox && !sandbox[1].includes('allow-same-origin'),
          'the page of an extension does not share the origin of the editor');
    check(webview.includes('default-src') && webview.includes("'none'"),
          'the page of an extension has rules of its own');

    // No picture is drawn without being cleaned.
    //
    // The pictures of the editor itself are its own: they are the ones of
    // `codicons.ts`, and they are named `icon_...`. Every other picture
    // comes from outside and is cleaned.
    for (const file of files) {
        const source = fs.readFileSync(file, 'utf8');
        const relative = path.relative(REPO_ROOT, file).replace(/\\/g, '/');
        let at = source.indexOf('unsafeSVG(');
        while (at !== -1) {
            const line = source.slice(source.lastIndexOf('\n', at) + 1, source.indexOf('\n', at));
            check(line.includes('sanitizeSvg(') || /\bicon_[a-zA-Z0-9_]+\b/.test(line),
                  `every picture of ${relative} is cleaned before it is drawn`);
            at = source.indexOf('unsafeSVG(', at + 1);
        }
    }

    // No name of a component is drawn as it is.
    for (const file of files) {
        const source = fs.readFileSync(file, 'utf8');
        const relative = path.relative(REPO_ROOT, file).replace(/\\/g, '/');
        check(!/unsafeHTML\(\s*`?<\s*\$\{/.test(source),
              `no name of a component is drawn as it is in ${relative}`);
    }

    // Nothing of the page is hardcoded, and nothing of it is read the old way.
    const main = fs.readFileSync(path.join(PAGE_ROOT, 'main.ts'), 'utf8');
    check(!main.includes('d:/vrutti'), 'no place of one machine is written into the page');
    check(!main.includes('escape(atob('), 'the payload of the core is read with the reader of the text');

    // The style of an extension is cleaned before it is drawn.
    check(main.includes('sanitizeCss('), 'the style of an extension is cleaned before it is drawn');

    // No text of an extension is drawn as it is.
    const console_ = fs.readFileSync(path.join(PAGE_ROOT, 'components', 'vrutti-debug-console.ts'), 'utf8');
    check(!console_.includes('.innerHTML='), 'no text of an extension is drawn as it is');

    // The keys of the terminal are the text of the user, and the text may
    // hold any letter of any alphabet. `btoa` alone throws on a letter above
    // U+00FF, so the text is written into bytes of UTF-8 first.
    const terminal = fs.readFileSync(path.join(PAGE_ROOT, 'components', 'vrutti-terminal.ts'), 'utf8');
    check(!/\bbtoa\(\s*data\s*\)/.test(terminal), 'the keys of the terminal are not handed to btoa as they are');
    check(terminal.includes('new TextEncoder().encode(data)'), 'the keys of the terminal are written into bytes of utf-8');
}

console.log('');
if (failures > 0) {
    console.error(`[test_page_safety] FAILED (${failures} of ${checks} checks)`);
    process.exit(1);
}
console.log(`[test_page_safety] OK: ${checks} checks`);
