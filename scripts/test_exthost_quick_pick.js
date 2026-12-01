// End-to-end test for the pickers of the extensions.
//
// The extension host is the real one. The test plays the part of the
// renderer, exactly like `scripts/test_exthost_activation.js` does, and it
// answers the calls of the host the way the core of Vrutti answers them:
//
//   vscode.window.showQuickPick(items)   -> MainThreadQuickOpen.$show
//                                           MainThreadQuickOpen.$setItems
//   vscode.window.showInputBox(options)  -> MainThreadQuickOpen.$input
//
// The test extension (`src/ext/test_exts/vrutti-hello`) has two commands that
// ask the user a question. The test runs them and checks that the answer of
// the renderer reaches the extension.
//
// The order of the calls matters: the host sends the picker first and the
// list of the things when the extension has the list. The renderer may
// therefore not answer the picker before the list has arrived -- the host
// would take that for "the user closed the picker".
//
// Usage:
//   node scripts/test_exthost_quick_pick.js [timeoutMs]

'use strict';

const path = require('path');
const fs = require('fs');

const { ExtHostHarness, REPO_ROOT } = require('./lib/exthost_harness');
const {
    describeExtension,
    buildInitData,
    buildWorkspaceData,
    buildConfigurationInitData,
} = require('./lib/init_data');

const TIMEOUT_MS = Number(process.argv[2] || 90000);

const TEST_EXTENSION_DIR = path.join(REPO_ROOT, 'src', 'ext', 'test_exts', 'vrutti-hello');
const TEST_EXTENSION_ROOT = path.join(TEST_EXTENSION_DIR, 'extension');
const TEST_EXTENSION_PKG = path.join(TEST_EXTENSION_ROOT, 'package.json');

const PICK_COMMAND = 'vrutti.hello.pick';
const ASK_COMMAND = 'vrutti.hello.ask';

// The number of the thing that the "user" chooses in the quick pick.
const CHOSEN = 1;

const failures = [];
function check(condition, message) {
    if (condition) {
        console.log(`  [PASS] ${message}`);
    } else {
        console.error(`  [FAIL] ${message}`);
        failures.push(message);
    }
}

async function main() {
    if (!fs.existsSync(TEST_EXTENSION_PKG)) {
        console.error(`[test] missing test extension manifest: ${TEST_EXTENSION_PKG}`);
        process.exit(1);
    }

    const description = describeExtension(TEST_EXTENSION_PKG, TEST_EXTENSION_ROOT);
    const initData = buildInitData({
        repoRoot: REPO_ROOT,
        workspaceFolder: REPO_ROOT,
        extensions: [description],
    });
    const workspaceData = buildWorkspaceData(REPO_ROOT);
    const configurationData = buildConfigurationInitData();

    const harness = new ExtHostHarness({ timeoutMs: TIMEOUT_MS, verbose: true });

    // --- the state of the test ------------------------------------------------
    //
    // The picker that waits for the answer of the user, the words of it and
    // the list of the things.
    let pendingShow = null;
    let showOptions = null;
    let shownItems = null;
    let inputOptions = null;

    // --- answer the host's calls into the renderer ----------------------------
    harness.on('request', (frame) => {
        const shape = shapeNameOf(harness, frame.proxyId);
        const key = `${shape}.${frame.method}`;

        switch (key) {
            case 'MainThreadQuickOpen.$show': {
                // The picker is not answered yet: the user has not chosen
                // anything. The answer comes when the list of the things has
                // arrived.
                pendingShow = frame;
                showOptions = frame.args && frame.args[1];
                console.log(`[test] the host asked for a picker: ${JSON.stringify(showOptions)}`);
                break;
            }

            case 'MainThreadQuickOpen.$setItems': {
                shownItems = frame.args && frame.args[1];
                harness.sendReply(frame.reqId, null);
                console.log(`[test] the host sent the list of the things: ${JSON.stringify(shownItems)}`);

                // The user chooses the thing of the number.
                if (pendingShow) {
                    harness.sendReply(pendingShow.reqId, CHOSEN);
                    pendingShow = null;
                }
                break;
            }

            case 'MainThreadQuickOpen.$input': {
                inputOptions = frame.args && frame.args[0];
                console.log(`[test] the host asked for a box: ${JSON.stringify(inputOptions)}`);
                harness.sendReply(frame.reqId, 'the name of the user');
                break;
            }

            case 'MainThreadCommands.$registerCommand':
                harness.sendReply(frame.reqId, null);
                break;

            case 'MainThreadOutputService.$createOutputChannel':
                harness.sendReply(frame.reqId, { id: 'vrutti-test-channel' });
                break;

            case 'MainThreadExtensionService.$onDidActivateExtension':
                harness.sendReply(frame.reqId, null);
                break;

            case 'MainThreadExtensionService.$onExtensionRuntimeError':
            case 'MainThreadExtensionService.$onExtensionActivationError':
                harness.sendReply(frame.reqId, null);
                break;

            case 'MainThreadErrors.$onUnexpectedError':
                harness.sendReply(frame.reqId, null);
                break;

            case 'MainThreadWorkspace.$getWorkspaceFolderId':
            case 'MainThreadWorkspace.$workspaceFolders':
                harness.sendReply(frame.reqId, null);
                break;

            case 'MainThreadWindow.$getInitialState':
                harness.sendReply(frame.reqId, { isFocused: true, isActive: true });
                break;

            case 'MainThreadLanguageModelTools.$getTools':
                harness.sendReply(frame.reqId, []);
                break;

            default:
                harness.sendReply(frame.reqId, null);
                break;
        }
    });

    await harness.start();

    // --- the handshake --------------------------------------------------------
    console.log('\n[test] step 1: waiting for the extension host to report ready');
    await harness.waitFor((f) => f.type === 'ready', TIMEOUT_MS, '"ready" frame');
    check(harness.ready, 'extension host reported ready');

    console.log('\n[test] step 2: sending init data');
    harness.sendInit(initData);

    console.log('\n[test] step 3: ExtHostConfiguration.$initializeConfiguration');
    await harness.sendShapeRequest(
        'ExtHostConfiguration', '$initializeConfiguration', [configurationData]
    ).promise;

    console.log('\n[test] step 4: ExtHostWorkspace.$initializeWorkspace');
    await harness.sendShapeRequest(
        'ExtHostWorkspace', '$initializeWorkspace', [workspaceData, true]
    ).promise;

    console.log('\n[test] step 5: ExtHostExtensionService.$activateByEvent("onStartupFinished")');
    await harness.sendShapeRequest(
        'ExtHostExtensionService', '$activateByEvent', ['onStartupFinished', 0]
    ).promise;

    // --- the extension must be there ------------------------------------------
    console.log('\n[test] step 6: waiting for the extension to register its commands');
    let registered = false;
    try {
        await harness.waitFor(
            (f) => f.type === 'request'
                && f.proxyId === harness.proxyIds.MainThreadCommands
                && f.method === '$registerCommand'
                && Array.isArray(f.args)
                && f.args[0] === PICK_COMMAND,
            Math.max(5000, TIMEOUT_MS - 5000),
            `MainThreadCommands.$registerCommand("${PICK_COMMAND}")`
        );
        registered = true;
    } catch (e) {
        console.error(`  [FAIL] ${e.message}`);
        failures.push(e.message);
    }
    check(registered, `extension registered the command "${PICK_COMMAND}"`);

    // --- the quick pick -------------------------------------------------------
    console.log('\n[test] step 7: the extension asks the user to choose');
    const pickCall = harness.sendShapeRequest(
        'ExtHostCommands', '$executeContributedCommand', [PICK_COMMAND]
    );

    let picked = null;
    try {
        picked = await pickCall.promise;
    } catch (e) {
        console.error(`  [FAIL] the command failed: ${e.message}`);
        failures.push(`the command failed: ${e.message}`);
    }

    check(showOptions && showOptions.placeHolder === 'pick one',
          `the host sent the words of the picker (got ${JSON.stringify(showOptions)})`);
    check(Array.isArray(shownItems) && shownItems.length === 3,
          `the host sent the three things of the extension (got ${JSON.stringify(shownItems)})`);
    check(Array.isArray(shownItems) && shownItems[CHOSEN] &&
              shownItems[CHOSEN].label === 'two' &&
              shownItems[CHOSEN].handle === CHOSEN,
          `the thing of the number carries the words of the extension (got ${JSON.stringify(shownItems && shownItems[CHOSEN])})`);
    check(picked === 'two',
          `the answer of the user reached the extension (got ${JSON.stringify(picked)})`);

    // --- the box in which something is written --------------------------------
    console.log('\n[test] step 8: the extension asks the user to write something');
    const askCall = harness.sendShapeRequest(
        'ExtHostCommands', '$executeContributedCommand', [ASK_COMMAND]
    );

    let written = null;
    try {
        written = await askCall.promise;
    } catch (e) {
        console.error(`  [FAIL] the command failed: ${e.message}`);
        failures.push(`the command failed: ${e.message}`);
    }

    check(inputOptions && inputOptions.prompt === 'your name',
          `the host sent the words of the box (got ${JSON.stringify(inputOptions)})`);
    check(written === 'the name of the user',
          `the text of the user reached the extension (got ${JSON.stringify(written)})`);

    // --- report ----------------------------------------------------------------
    const runtimeErrors = harness.hostRequests.filter(
        (f) => f.method === '$onExtensionRuntimeError' || f.method === '$onExtensionActivationError'
    );
    check(runtimeErrors.length === 0, 'no extension runtime/activation errors were reported');

    harness.sendTerminate();
    await new Promise((r) => setTimeout(r, 500));
    harness.stop();

    console.log('');
    if (failures.length > 0) {
        console.error(`[test] FAILED (${failures.length} assertion(s)):`);
        for (const f of failures) console.error(`         - ${f}`);
        process.exit(1);
    }

    console.log('[test] OK: an extension asked the user a question through the real extension host');
    process.exit(0);
}

/** Maps a numeric proxyId back to its shape name using the generated table. */
function shapeNameOf(harness, proxyId) {
    for (const [name, id] of Object.entries(harness.proxyIds)) {
        if (id === proxyId) return name;
    }
    return `Unknown(${proxyId})`;
}

main().catch((err) => {
    console.error('[test] FATAL:', err);
    process.exit(1);
});
