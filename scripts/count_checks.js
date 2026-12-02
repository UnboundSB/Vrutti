// Counts the checks of every suite, one by one, from the output of ctest -V.
//
// Usage:
//   ctest --test-dir build -V 2>&1 | node scripts/count_checks.js
//
// The suites do not all print their number in the same way: some print
// "OK: 43 checks", some print one line per check. The counter therefore
// takes the number that the suite itself prints when it prints one, and
// counts the lines of the checks otherwise.

'use strict';

let text = '';
process.stdin.setEncoding('utf8');
process.stdin.on('data', chunk => { text += chunk; });
process.stdin.on('end', () => {
    const lines = text.split(/\r?\n/);

    // The blocks of the tests, in the order they ran.
    const blocks = [];
    let current = null;
    for (const line of lines) {
        const start = /^\s*Start\s+(\d+):\s+(\S+)/.exec(line);
        if (start) {
            current = { index: start[1], name: start[2], lines: [] };
            blocks.push(current);
            continue;
        }
        if (current) current.lines.push(line);
    }

    let total = 0;
    for (const block of blocks) {
        const body = block.lines.join('\n');

        // The number that the suite prints itself.
        let count = 0;
        const declared = /(?:OK|PASSED)[^\n]*?(\d+)\s+(?:checks|assertions)/i.exec(body);
        if (declared) {
            count = parseInt(declared[1], 10);
        } else {
            // Otherwise, one line per check.
            const passed = body.match(/\[\s*PASS\s*\]/g) || [];
            const ok = body.match(/\[\s*OK\s*\]/g) || [];
            count = passed.length + ok.length;
        }

        total += count;
        console.log(`${block.name} = ${count}`);
    }

    console.log(`TOTAL = ${total}`);
});
