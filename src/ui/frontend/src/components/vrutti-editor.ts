import { LitElement, html, css } from 'lit';
import { customElement, property, query, state } from 'lit/decorators.js';
import { notifyInPage } from '../core/dialogs';
import { EditorState, StateField, StateEffect, RangeSet, RangeSetBuilder } from '@codemirror/state';
import { EditorView, keymap, lineNumbers, highlightActiveLineGutter, highlightSpecialChars, drawSelection, dropCursor, rectangularSelection, crosshairCursor, highlightActiveLine, gutter, GutterMarker, Decoration, DecorationSet, hoverTooltip } from '@codemirror/view';
import { defaultKeymap, history, historyKeymap } from '@codemirror/commands';
import { searchKeymap, highlightSelectionMatches } from '@codemirror/search';
import { autocompletion, completionKeymap, closeBrackets, closeBracketsKeymap, completeAnyWord, type CompletionContext as CmCompletionContext } from '@codemirror/autocomplete';
import { lintKeymap } from '@codemirror/lint';
import { bracketMatching, foldGutter, foldKeymap, indentOnInput, syntaxHighlighting, defaultHighlightStyle, HighlightStyle } from '@codemirror/language';
import { tags as t } from '@lezer/highlight';
import { oneDark } from '@codemirror/theme-one-dark';
import { javascript } from '@codemirror/lang-javascript';
import { cpp } from '@codemirror/lang-cpp';
import { json } from '@codemirror/lang-json';
import { python } from '@codemirror/lang-python';
import { showMinimap } from '@replit/codemirror-minimap';
const breakpointEffect = StateEffect.define<{pos: number, on: boolean}>({
    map: (val, mapping) => ({pos: mapping.mapPos(val.pos), on: val.on})
});

const executionLineEffect = StateEffect.define<number | null>();
const executionLineMark = Decoration.line({class: "cm-execution-line"});
const executionLineState = StateField.define<DecorationSet>({
    create() { return Decoration.none; },
    update(set, transaction) {
        set = set.map(transaction.changes);
        for (let e of transaction.effects) {
            if (e.is(executionLineEffect)) {
                if (e.value === null) {
                    set = Decoration.none;
                } else {
                    set = Decoration.set([executionLineMark.range(e.value)]);
                }
            }
        }
        return set;
    },
    provide: f => EditorView.decorations.from(f)
});

const breakpointMarker = new class extends GutterMarker {
    toDOM() {
        let span = document.createElement("span");
        span.className = "cm-breakpoint";
        return span;
    }
};

const breakpointState = StateField.define<RangeSet<GutterMarker>>({
    create() { return RangeSet.empty; },
    update(set, transaction) {
        set = set.map(transaction.changes);
        for (let e of transaction.effects) {
            if (e.is(breakpointEffect)) {
                if (e.value.on)
                    set = set.update({add: [breakpointMarker.range(e.value.pos)]});
                else
                    set = set.update({filter: from => from !== e.value.pos});
            }
        }
        return set;
    }
});

function toggleBreakpoint(view: EditorView, pos: number) {
    let breakpoints = view.state.field(breakpointState);
    let hasBreakpoint = false;
    breakpoints.between(pos, pos, () => {hasBreakpoint = true});
    view.dispatch({
        effects: breakpointEffect.of({pos, on: !hasBreakpoint})
    });
    
    setTimeout(() => {
        let newBreakpoints = view.state.field(breakpointState);
        let lines: number[] = [];
        let iter = newBreakpoints.iter();
        while (iter.value !== null) {
            lines.push(view.state.doc.lineAt(iter.from).number);
            iter.next();
        }
        
        const host = view.dom.getRootNode() as ShadowRoot;
        const hostEl = host?.host as any;
        if (hostEl && hostEl.filePath) {
            if (!(window as any).vruttiBreakpoints) {
                (window as any).vruttiBreakpoints = {};
            }
            (window as any).vruttiBreakpoints[hostEl.filePath] = lines;

            window.dispatchEvent(new CustomEvent('vrutti-breakpoints-changed', {
                detail: { 
                    file: hostEl.filePath,
                    lines
                }
            }));
        }
    }, 0);
}

const breakpointGutter = [
    breakpointState,
    gutter({
        class: "cm-breakpoint-gutter",
        markers: v => v.state.field(breakpointState),
        initialSpacer: () => breakpointMarker,
        domEventHandlers: {
            mousedown(view, line) {
                toggleBreakpoint(view, line.from);
                return true;
            }
        }
    })
];

export const setTokensEffect = StateEffect.define<any[]>();

export const textmateTokensField = StateField.define<DecorationSet>({
    create() { return Decoration.none; },
    update(decorations, tr) {
        let newDecorations = decorations.map(tr.changes);
        for (let e of tr.effects) {
            if (e.is(setTokensEffect)) {
                const tokensArray = e.value;
                const builder = new RangeSetBuilder<Decoration>();
                const doc = tr.state.doc;
                const tokenColors = (window as any).vruttiActiveThemeTokenColors || [];
                
                for (let i = 0; i < tokensArray.length; i++) {
                    if (i >= doc.lines) break;
                    const line = doc.line(i + 1);
                    const lineTokens = tokensArray[i];
                    for (const t of lineTokens) {
                        if (t.startIndex === t.endIndex) continue;
                        
                        let color = null;
                        for (let j = t.scopes.length - 1; j >= 0; j--) {
                            const scope = t.scopes[j];
                            for (const rule of tokenColors) {
                                if (!rule.scope) continue;
                                const ruleScopes = Array.isArray(rule.scope) ? rule.scope : rule.scope.split(',').map((s: string) => s.trim());
                                for (const rs of ruleScopes) {
                                    if (scope === rs || scope.startsWith(rs + '.')) {
                                        if (rule.settings && rule.settings.foreground) {
                                            color = rule.settings.foreground;
                                            break;
                                        }
                                    }
                                }
                                if (color) break;
                            }
                            if (color) break;
                        }
                        
                        if (color) {
                            builder.add(line.from + t.startIndex, line.from + t.endIndex, Decoration.mark({
                                attributes: { style: `color: ${color}` }
                            }));
                        }
                    }
                }
                newDecorations = builder.finish();
            }
        }
        return newDecorations;
    },
    provide: f => EditorView.decorations.from(f)
});

@customElement('vrutti-editor')
export class VruttiEditor extends LitElement {
    static styles = css`
        :host {
            display: flex;
            flex-direction: column;
            width: 100%;
            height: 100%;
            background-color: var(--vrutti-bg, #1e1e1e);
            overflow: hidden;
            min-width: 0;
            min-height: 0;
        }

        #editor-container {
            flex: 1 1 0%;
            overflow: hidden;
            position: relative;
            min-width: 0;
            min-height: 0;
        }

        .cm-editor {
            height: 100%;
        }

        .cm-scroller {
            font-family: var(--vrutti-editor-font, 'Consolas', 'Courier New', monospace);
            font-size: var(--vrutti-editor-font-size, 14px);
        }
        
        .cm-breakpoint-gutter {
            width: 20px;
            cursor: pointer;
            margin-right: 4px;
        }
        
        .cm-breakpoint {
            display: inline-block;
            width: 10px;
            height: 10px;
            background-color: #f7768e;
            border-radius: 50%;
            margin-top: 5px;
            margin-left: 5px;
        }

        .cm-execution-line {
            background-color: rgba(158, 206, 106, 0.2);
            border-left: 3px solid #9ece6a;
        }

        ::-webkit-scrollbar {
            width: 10px;
            height: 10px;
            background: transparent;
        }

        ::-webkit-scrollbar-thumb {
            background: transparent;
            border-radius: 5px;
        }

        :hover::-webkit-scrollbar-thumb {
            background-color: rgba(122, 162, 247, 0.4);
        }
    `;

    @property({ type: String }) filePath = '';
    @query('#editor-container') editorContainer!: HTMLElement;

    @state() private _fileContent: string = '';
    private _editorView?: EditorView;
    private _saveTimeout?: number;
    private _wordWrap: boolean = false;
    private _autoSave: boolean = true;

    private _settingsHandler = (e: Event) => {
        const detail = (e as CustomEvent).detail;
        if (detail.key === 'editor.wordWrap') {
            this._wordWrap = detail.value;
            if (this._editorView) {
                // Reconfigure word wrap dynamically
                this.initEditor();
            }
        } else if (detail.key === 'files.autoSave') {
            this._autoSave = detail.value;
        } else if (detail.key === 'editor.fontSize') {
            this.style.setProperty('--vrutti-editor-font-size', `${detail.value}px`);
        } else if (detail.key === 'editor.fontFamily') {
            this.style.setProperty('--vrutti-editor-font', detail.value);
        }
    };

    private _isDarkTheme: boolean = true;
    
    private _themeHandler = (e: Event) => {
        const detail = (e as CustomEvent).detail;
        if (this._isDarkTheme !== detail.isDark) {
            this._isDarkTheme = detail.isDark;
            if (this._editorView) {
                this.initEditor();
                this.requestTokens();
            }
        }
    };
    
    private _ipcHandler = (e: Event) => {
        const msg = (e as CustomEvent).detail;
        
        // IPC message filtering: only process editor-related messages
        // Early return for irrelevant messages to avoid unnecessary processing
        if (!msg.method || !msg.method.startsWith('editor/')) {
            return;
        }
        
        if (msg.method === 'editor/tokens' && msg.params && msg.params.fileId === this.filePath) {
            if (this._editorView) {
                this._editorView.dispatch({
                    effects: setTokensEffect.of(msg.params.tokens)
                });
            }
        } else if (msg.method === 'editor/hover' && msg.params) {
            const resolve = this._hoverResolvers.get(msg.params.requestId);
            if (resolve) {
                this._hoverResolvers.delete(msg.params.requestId);
                resolve(msg.params.hover || null);
            }
        } else if (msg.method === 'editor/completion' && msg.params) {
            const resolve = this._completionResolvers.get(msg.params.requestId);
            if (resolve) {
                this._completionResolvers.delete(msg.params.requestId);
                resolve(msg.params.list || null);
            }
        }
    };

    // The hover of a word. The page asks the core for the words of the
    // hover, and the core asks the providers that the extensions
    // registered. The answer comes back as an event of the page, and the
    // resolver of the question that asked for it takes it. A hover that
    // never comes back does not hold the page: the question is given up on
    // after a while.
    private _hoverReqId = 0;
    private _hoverResolvers = new Map<number, (hover: any | null) => void>();

    // The completions of the extensions. The answer of the host is the
    // compacted form of the list: the ranges of the result are in `a`, the
    // completions are in `b`, and every completion holds its words in
    // single letters -- the label is `a`, the kind is `b`, the detail is
    // `c`, the text to insert is `h`.
    private _completionReqId = 0;
    private _completionResolvers = new Map<number, (list: any | null) => void>();
    private _completionInFlight = false;

    private _completionKind(kind: number | undefined): string | undefined {
        switch (kind) {
            case 1: return 'method';
            case 2: return 'function';
            case 3: return 'constructor';
            case 4: return 'field';
            case 5: return 'variable';
            case 6: return 'class';
            case 7: return 'interface';
            case 8: return 'namespace';
            case 9: return 'property';
            case 13: return 'keyword';
            case 14: return 'text';
            case 20: return 'constant';
            default: return undefined;
        }
    }

    private _completionSource = (cmContext: CmCompletionContext) => {
        if (!this.filePath || !this._editorView) return null;
        if (this._completionInFlight) return null;
        const word = cmContext.matchBefore(/[\w.$]/);
        if (!word && !cmContext.explicit) return null;
        if (word && (word.to - word.from) === 0 && !cmContext.explicit) return null;

        const requestId = ++this._completionReqId;
        this._completionInFlight = true;
        const answer = new Promise<any | null>((resolve) => {
            this._completionResolvers.set(requestId, resolve);
            if ((window as any).sendIpcMessage) {
                const line = cmContext.state.doc.lineAt(cmContext.pos);
                (window as any).sendIpcMessage('languages/completion', JSON.stringify({
                    requestId: requestId,
                    fileId: this.filePath,
                    line: line.number - 1,
                    character: cmContext.pos - line.from
                }));
            } else {
                resolve(null);
                return;
            }
            setTimeout(() => {
                if (this._completionResolvers.has(requestId)) {
                    this._completionResolvers.delete(requestId);
                    resolve(null);
                }
            }, 3000);
        });
        return answer.then(list => {
            this._completionInFlight = false;
            if (!list) return null;
            const completions: any[] = Array.isArray(list.b) ? list.b : [];
            const options: any[] = [];
            for (const d of completions) {
                const label = typeof d.a === 'string' ? d.a : (d.a && d.a.label);
                if (!label) continue;
                options.push({
                    label: label,
                    detail: typeof d.c === 'string' ? d.c : undefined,
                    type: this._completionKind(d.b),
                    apply: typeof d.h === 'string' ? d.h : undefined,
                    boost: d.g ? 1 : 0
                });
            }
            if (options.length === 0) return null;
            return { from: word ? word.from : cmContext.pos, options, validFor: undefined };
        });
    };

    private _hoverSource = (view: EditorView, pos: number) => {
        if (!this.filePath || !this._editorView) return null;
        const line = view.state.doc.lineAt(pos);
        const requestId = ++this._hoverReqId;
        const answer = new Promise<any | null>((resolve) => {
            this._hoverResolvers.set(requestId, resolve);
            if ((window as any).sendIpcMessage) {
                // The page counts the lines of a place from zero; the core
                // moves it on the way through to the host.
                (window as any).sendIpcMessage('languages/hover', JSON.stringify({
                    requestId: requestId,
                    fileId: this.filePath,
                    line: line.number - 1,
                    character: pos - line.from
                }));
            } else {
                resolve(null);
                return;
            }
            setTimeout(() => {
                if (this._hoverResolvers.has(requestId)) {
                    this._hoverResolvers.delete(requestId);
                    resolve(null);
                }
            }, 3000);
        });
        return answer.then(hover => {
            if (!hover) return null;
            const container = hover.hover && hover.hover.contents ? hover.hover.contents : (hover.contents || []);
            const texts: string[] = [];
            for (const piece of container) {
                if (piece && typeof piece.value === 'string' && piece.value.trim()) texts.push(piece.value);
            }
            if (texts.length === 0) return null;
            return {
                pos: pos,
                create: () => {
                    const dom = document.createElement('div');
                    dom.textContent = texts.join('\n\n');
                    dom.setAttribute('style', 'max-width: 480px; white-space: pre-wrap; word-break: break-word; font-size: 12px; line-height: 1.5; color: var(--vrutti-text-bright, #c0caf5); padding: 6px 8px;');
                    return { dom };
                }
            };
        });
    };

    private requestTokens() {
        if (!this.filePath || !this._fileContent) return;
        const ext = this.filePath.split('.').pop()?.toLowerCase();
        let langId = 'plaintext';
        if (ext === 'js' || ext === 'ts') langId = 'javascript'; // roughly map
        else if (ext === 'cpp' || ext === 'h') langId = 'cpp';
        else if (ext === 'py') langId = 'python';
        else if (ext === 'json') langId = 'json';
        else langId = ext || 'plaintext';
        
        window.dispatchEvent(new CustomEvent('vrutti-ipc', {
            detail: {
                method: 'editor/tokenize',
                languageId: langId,
                fileId: this.filePath,
                text: this._fileContent
            }
        }));
    }

    constructor() {
        super();
        try {
            const applied = localStorage.getItem('vrutti-applied-theme');
            if (applied) {
                const t = JSON.parse(applied);
                this._isDarkTheme = t.uiTheme === 'vs-dark';
            }
        } catch(e) {}
    }

    connectedCallback() {
        super.connectedCallback();
        window.addEventListener('setting-changed', this._settingsHandler as EventListener);
        window.addEventListener('editor-action', this._editorActionHandler as EventListener);
        window.addEventListener('theme-loaded', this._themeHandler as EventListener);
        window.addEventListener('vrutti-ipc', this._ipcHandler as EventListener);
    }

    private _editorActionHandler = (e: Event) => {
        const detail = (e as CustomEvent).detail;
        if (!this._editorView) return;
        const view = this._editorView;
        
        switch (detail.action) {
            case 'Undo':
                import('@codemirror/commands').then(m => m.undo(view));
                break;
            case 'Redo':
                import('@codemirror/commands').then(m => m.redo(view));
                break;
            case 'Cut':
                document.execCommand('cut');
                break;
            case 'Copy':
                document.execCommand('copy');
                break;
            case 'Paste':
                navigator.clipboard.readText().then(text => {
                   const selection = view.state.selection.main;
                   view.dispatch({
                       changes: {from: selection.from, to: selection.to, insert: text},
                       selection: {anchor: selection.from + text.length}
                   });
                }).catch(() => document.execCommand('paste'));
                break;
            case 'Find':
            case 'Replace':
                import('@codemirror/search').then(m => m.openSearchPanel(view));
                break;
            case 'Select All':
                import('@codemirror/commands').then(m => m.selectAll(view));
                break;
            case 'Expand Selection':
                import('@codemirror/commands').then(m => m.selectLine(view));
                break;
            case 'Add Cursor Above':
                // best effort mapping if available
                import('@codemirror/commands').then(m => { if(m.cursorLineUp) m.cursorLineUp(view); });
                break;
            case 'Add Cursor Below':
                import('@codemirror/commands').then(m => { if(m.cursorLineDown) m.cursorLineDown(view); });
                break;
            case 'Add Cursors to Line Ends':
                // Not standard CM6 but we'll try if a similar command exists
                break;
            case 'Add Next Occurrence':
                import('@codemirror/search').then(m => { if(m.selectNextOccurrence) m.selectNextOccurrence(view); });
                break;
            case 'Add Previous Occurrence':
                // Not standard but might exist in search
                break;
            case 'Select All Occurrences':
                import('@codemirror/search').then(m => { if(m.selectMatches) m.selectMatches(view); });
                break;
            case 'Toggle Line Comment':
                import('@codemirror/commands').then(m => { if(m.toggleLineComment) m.toggleLineComment(view); });
                break;
            case 'Toggle Block Comment':
                import('@codemirror/commands').then(m => { if(m.toggleBlockComment) m.toggleBlockComment(view); });
                break;
            case 'Shrink Selection':
                break;
            case 'Copy Line Up':
                import('@codemirror/commands').then(m => { if(m.copyLineUp) m.copyLineUp(view); });
                break;
            case 'Copy Line Down':
                import('@codemirror/commands').then(m => { if(m.copyLineDown) m.copyLineDown(view); });
                break;
            case 'Move Line Up':
                import('@codemirror/commands').then(m => { if(m.moveLineUp) m.moveLineUp(view); });
                break;
            case 'Move Line Down':
                import('@codemirror/commands').then(m => { if(m.moveLineDown) m.moveLineDown(view); });
                break;
            case 'Duplicate Selection':
                // Generic duplicate line/selection fallback if exact command missing
                import('@codemirror/commands').then(m => { if(m.copyLineDown) m.copyLineDown(view); });
                break;
            case 'Go to Line/Column':
                import('@codemirror/search').then(m => { if(m.gotoLine) m.gotoLine(view); });
                break;
            case 'Go to Definition':
            case 'Go to Declaration':
            case 'Go to Type Definition':
            case 'Go to Implementations':
            case 'Go to References':
                notifyInPage(`Language server required for ${detail.action}`);
                break;
            case 'Next Problem':
                import('@codemirror/lint').then(m => { if(m.nextDiagnostic) m.nextDiagnostic(view); });
                break;
            case 'Previous Problem':
                import('@codemirror/lint').then(m => { if(m.previousDiagnostic) m.previousDiagnostic(view); });
                break;
            case 'Save':
                this.saveFile();
                break;
        }
    };

    async firstUpdated() {
        if (this.filePath) {
            await this.loadFile();
            this.initEditor();
        }
    }

    updated(changedProperties: Map<string, any>) {
        if (changedProperties.has('filePath')) {
            if (this.filePath !== changedProperties.get('filePath')) {
                this.loadFile().then(() => {
                    if (this._editorView) {
                        this._editorView.dispatch({
                            changes: { from: 0, to: this._editorView.state.doc.length, insert: this._fileContent }
                        });
                        this.requestTokens();
                    } else {
                        this.initEditor();
                        this.requestTokens();
                    }
                });
            }
        }
    }



    private getLanguageExtension() {
        const ext = this.filePath.split('.').pop()?.toLowerCase();
        switch (ext) {
            case 'js':
            case 'ts':
                return javascript({ typescript: ext === 'ts' });
            case 'cpp':
            case 'h':
            case 'c':
            case 'hpp':
                return cpp();
            case 'json':
                return json();
            case 'py':
                return python();
            default:
                return []; // No specific language, default behavior
        }
    }

    private buildHighlightStyle(tokenColors: any[]) {
        const specs: any[] = [];
        let keywordColor, stringColor, functionColor, numberColor, commentColor, variableColor, typeColor, operatorColor;
        
        for (const rule of tokenColors) {
            const scope = rule.scope;
            const settings = rule.settings;
            if (!settings || !settings.foreground) continue;
            
            const scopes = Array.isArray(scope) ? scope : (scope ? scope.split(',') : []);
            for (let s of scopes) {
                s = s.trim();
                if (s.startsWith('keyword') || s.startsWith('storage')) keywordColor = keywordColor || settings.foreground;
                if (s.startsWith('string')) stringColor = stringColor || settings.foreground;
                if (s.startsWith('entity.name.function') || s.startsWith('support.function')) functionColor = functionColor || settings.foreground;
                if (s.startsWith('constant.numeric')) numberColor = numberColor || settings.foreground;
                if (s.startsWith('comment')) commentColor = commentColor || settings.foreground;
                if (s.startsWith('variable') || s.startsWith('entity.name.variable')) variableColor = variableColor || settings.foreground;
                if (s.startsWith('entity.name.type') || s.startsWith('support.type') || s.startsWith('entity.name.class') || s.startsWith('support.class')) typeColor = typeColor || settings.foreground;
                if (s.startsWith('keyword.operator')) operatorColor = operatorColor || settings.foreground;
            }
        }
        
        if (keywordColor) specs.push({ tag: [t.keyword, t.modifier, t.controlKeyword, t.moduleKeyword], color: keywordColor });
        if (stringColor) specs.push({ tag: [t.string, t.special(t.string)], color: stringColor });
        if (functionColor) specs.push({ tag: [t.function(t.variableName), t.function(t.propertyName)], color: functionColor });
        if (numberColor) specs.push({ tag: [t.number, t.bool, t.integer, t.float], color: numberColor });
        if (commentColor) specs.push({ tag: [t.lineComment, t.blockComment, t.comment], color: commentColor, fontStyle: 'italic' });
        if (variableColor) specs.push({ tag: [t.variableName, t.propertyName, t.name], color: variableColor });
        if (typeColor) specs.push({ tag: [t.typeName, t.className, t.namespace], color: typeColor });
        if (operatorColor) specs.push({ tag: [t.operator, t.arithmeticOperator, t.logicOperator], color: operatorColor });
        
        return HighlightStyle.define(specs);
    }

    private getThemeExtension() {
        try {
            const applied = localStorage.getItem('vrutti-applied-theme');
            if (applied) {
                const tTheme = JSON.parse(applied);
                    if (tTheme.tokenColors) {
                        (window as any).vruttiActiveThemeTokenColors = tTheme.tokenColors;
                        const style = this.buildHighlightStyle(tTheme.tokenColors);
                        const bg = tTheme.colors?.['--vrutti-bg'] || (this._isDarkTheme ? '#1e1e1e' : '#ffffff');
                        const fg = tTheme.colors?.['--vrutti-text-bright'] || tTheme.colors?.['--vrutti-text'] || (this._isDarkTheme ? '#d4d4d4' : '#333333');
                        const selection = tTheme.colors?.['editor.selectionBackground'] || (this._isDarkTheme ? '#264f78' : '#add6ff');
                        
                        const baseTheme = EditorView.theme({
                            "&": { color: fg, backgroundColor: bg },
                            ".cm-content": { caretColor: fg },
                            ".cm-cursor, .cm-dropCursor": { borderLeftColor: fg },
                            "&.cm-focused .cm-selectionBackground, .cm-selectionBackground, .cm-content ::selection": { backgroundColor: selection },
                            ".cm-activeLine": { backgroundColor: "transparent" },
                            ".cm-gutters": { backgroundColor: bg, color: fg, borderRight: "none" }
                        }, { dark: this._isDarkTheme });
                        
                        return [baseTheme, syntaxHighlighting(style), textmateTokensField];
                    }
            }
        } catch(e) {
            console.error('Error generating theme extension', e);
        }
        
        return this._isDarkTheme ? oneDark : [];
    }

    private async loadFile() {
        try {
            let actualPath = this.filePath;
            if (actualPath.startsWith('file:///')) actualPath = actualPath.substring(8);
            else if (actualPath.startsWith('file://')) actualPath = actualPath.substring(7);

            // Read file properly using the C++ backend
            const rawContent = await (window as any).vruttiReadFile(actualPath);
            this._fileContent = rawContent;
        } catch (e) {
            console.error("Failed to load file:", e);
            this._fileContent = "// Failed to load file.";
        }
    }

    private async saveFile() {
        if (!this._editorView) return;
        const currentContent = this._editorView.state.doc.toString();
        try {
            let actualPath = this.filePath;
            if (actualPath.startsWith('file:///')) actualPath = actualPath.substring(8);
            else if (actualPath.startsWith('file://')) actualPath = actualPath.substring(7);

            const result = await (window as any).vruttiWriteFile(actualPath, currentContent);
            const parsed = JSON.parse(result);
            if (parsed.success) {
                console.log("File saved successfully.");
            } else {
                console.error("Failed to save file.");
            }
        } catch (e) {
            console.error("Error saving file:", e);
        }
    }

    public getEditorView() {
        return this._editorView;
    }

    /**
     * Saves the text of the editor to a path that the user has picked.
     *
     * The path is one that the core remembers already, because the dialog
     * of "save as" has told the core about it. The answer says whether the
     * file was written.
     */
    public async saveAs(newPath: string): Promise<boolean> {
        if (!this._editorView) return false;
        const currentContent = this._editorView.state.doc.toString();
        try {
            const result = await (window as any).vruttiWriteFile(newPath, currentContent);
            const parsed = JSON.parse(result);
            if (parsed.success) {
                // The saves that follow go to the new file.
                this.filePath = newPath;
                return true;
            }
            notifyInPage('The file could not be saved');
            return false;
        } catch (e) {
            console.error('Save As failed:', e);
            notifyInPage('The file could not be saved');
            return false;
        }
    }

    public setExecutionLine(line: number | null) {
        if (!this._editorView) return;
        if (line === null) {
            this._editorView.dispatch({ effects: executionLineEffect.of(null) });
            return;
        }
        const doc = this._editorView.state.doc;
        if (line < 1 || line > doc.lines) return;
        const pos = doc.line(line).from;
        this._editorView.dispatch({ effects: executionLineEffect.of(pos) });
    }

    private initEditor() {
        if (this._editorView) {
            this._editorView.destroy();
        }

        const saveKeymap = keymap.of([
            {
                key: "Mod-s",
                run: () => {
                    this.saveFile();
                    return true;
                },
                preventDefault: true
            },
            {
                key: "Enter",
                run: () => {
                    this.saveFile();
                    return false; // let the default enter behavior continue (insert newline)
                }
            }
        ]);

        const updateListener = EditorView.updateListener.of((update) => {
            if (update.selectionSet || update.docChanged) {
                const head = update.state.selection.main.head;
                const line = update.state.doc.lineAt(head);
                window.dispatchEvent(new CustomEvent('editor-cursor-changed', {
                    detail: { line: line.number, col: head - line.from + 1 }
                }));
            }
            if (update.docChanged) {
                this._fileContent = update.state.doc.toString();
                if ((this as any)._tokenTimeout) clearTimeout((this as any)._tokenTimeout);
                (this as any)._tokenTimeout = setTimeout(() => {
                    this.requestTokens();
                }, 200); // Debounce tokenization

                if (this._saveTimeout) {
                    clearTimeout(this._saveTimeout);
                }
                if (this._autoSave) {
                    this._saveTimeout = window.setTimeout(() => {
                        this.saveFile();
                    }, 800); // Auto-save after 800ms of inactivity
                }
            }
        });

        const extensions = [
            breakpointGutter,
            lineNumbers({
                domEventHandlers: {
                    mousedown(view, line) {
                        toggleBreakpoint(view, line.from);
                        return true;
                    }
                }
            }),
            highlightActiveLineGutter(),
            highlightSpecialChars(),
            history(),
            foldGutter(),
            drawSelection(),
            dropCursor(),
            EditorState.allowMultipleSelections.of(true),
            indentOnInput(),
            syntaxHighlighting(defaultHighlightStyle, { fallback: true }),
            bracketMatching(),
            closeBrackets(),
            autocompletion({
                override: [this._completionSource, completeAnyWord]
            }),
            hoverTooltip(this._hoverSource, { hoverTime: 300 }),
            rectangularSelection(),
            crosshairCursor(),
            highlightActiveLine(),
            highlightSelectionMatches(),
            keymap.of([
                ...closeBracketsKeymap,
                ...defaultKeymap,
                ...searchKeymap,
                ...historyKeymap,
                ...foldKeymap,
                ...completionKeymap,
                ...lintKeymap
            ]),
            this.getThemeExtension(),
            saveKeymap,
            updateListener,
            executionLineState,
            this.getLanguageExtension(),
            showMinimap.compute(['doc'], () => {
                return {
                    create: () => {
                        const dom = document.createElement('div');
                        dom.style.cssText = 'width: 120px; height: 100%; border-left: 1px solid var(--vrutti-surface-border); background: var(--vrutti-surface); overflow: hidden; position: absolute; right: 0; top: 0; bottom: 0; opacity: 0.8; z-index: 10;';
                        return { dom };
                    },
                    displayText: 'blocks',
                    showOverlay: 'mouse-over'
                };
            })
        ];

        if (this._wordWrap) {
            extensions.push(EditorView.lineWrapping);
        }

        const state = EditorState.create({
            doc: this._fileContent,
            extensions: extensions
        });

        this._editorView = new EditorView({
            state,
            parent: this.editorContainer
        });
    }

    disconnectedCallback() {
        super.disconnectedCallback();
        window.removeEventListener('setting-changed', this._settingsHandler as EventListener);
        window.removeEventListener('editor-action', this._editorActionHandler as EventListener);
        window.removeEventListener('theme-loaded', this._themeHandler as EventListener);
        window.removeEventListener('vrutti-ipc', this._ipcHandler as EventListener);
    }

    public dispose() {
        if (this._saveTimeout) {
            clearTimeout(this._saveTimeout);
            this._saveTimeout = undefined;
        }
        if (this._editorView) {
            this._editorView.destroy();
            this._editorView = undefined;
        }
    }



    render() {
        return html`
            <div id="editor-container"></div>
        `;
    }
}
