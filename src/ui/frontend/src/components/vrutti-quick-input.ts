import { LitElement, html, css } from 'lit';
import { customElement, state, query } from 'lit/decorators.js';

// -----------------------------------------------------------------------------
// vrutti-quick-input -- the pickers of the extensions.
//
// The core asks the page to show a picker when an extension asks the user a
// question:
//
//     vscode.window.showQuickPick(items)   -> quickinput/show, quickinput/items
//     vscode.window.showInputBox(options)  -> quickinput/show
//
// The page shows the picker and gives the choice of the user back to the
// core, which gives it to the extension. The number of the picker is the one
// the core gave: it is the way the two sides find each other.
//
// The list of the things of a quick pick comes after the picker itself: the
// extension may need a moment to gather them.
// -----------------------------------------------------------------------------

// A thing of a quick pick, as the extension host sends it.
interface QuickItem {
    type?: string;          // 'separator' is the line between the things
    label?: string;
    description?: string;
    detail?: string;
    handle?: number;        // the number of the thing in the list of the extension
    picked?: boolean;
    alwaysShow?: boolean;
}

@customElement('vrutti-quick-input')
export class VruttiQuickInput extends LitElement {
    static styles = css`
        :host {
            display: block;
        }

        .overlay {
            position: fixed;
            top: 0; left: 0; right: 0; bottom: 0;
            background: rgba(0, 0, 0, 0.4);
            z-index: 10001;
            display: flex;
            justify-content: center;
            align-items: flex-start;
            padding-top: 10vh;
        }

        .palette {
            width: 600px;
            max-width: 90vw;
            background: var(--vrutti-bg-dark, #1e1e1e);
            border: 1px solid #3b4261;
            border-radius: 8px;
            box-shadow: 0 8px 32px rgba(0, 0, 0, 0.6);
            display: flex;
            flex-direction: column;
            overflow: hidden;
            font-family: var(--vrutti-font, 'Inter', -apple-system, sans-serif);
        }

        .title {
            padding: 10px 16px 0 16px;
            font-size: 12px;
            color: #565f89;
        }

        .input-container {
            padding: 12px 16px;
            border-bottom: 1px solid #3b4261;
        }

        input {
            width: 100%;
            background: #1a1b26;
            border: 1px solid #7aa2f7;
            border-radius: 4px;
            color: #c0caf5;
            padding: 8px 12px;
            font-family: inherit;
            font-size: 14px;
            outline: none;
            box-sizing: border-box;
        }

        .prompt {
            padding: 8px 2px 0 2px;
            font-size: 12px;
            color: #565f89;
            white-space: pre-wrap;
        }

        .error {
            padding: 8px 2px 0 2px;
            font-size: 12px;
            color: #f7768e;
            white-space: pre-wrap;
        }

        .results {
            max-height: 400px;
            overflow-y: auto;
            padding: 4px 0;
        }

        .result-item {
            padding: 6px 16px;
            cursor: pointer;
            color: #c0caf5;
            display: flex;
            align-items: center;
            gap: 8px;
        }

        .result-item.selected {
            background: rgba(122, 162, 247, 0.2);
        }

        .result-item:hover {
            background: #292e42;
        }

        .result-item.checked .item-label {
            color: #7aa2f7;
        }

        .item-label {
            font-weight: 500;
        }

        .item-description {
            color: #a9b1d6;
            font-size: 12px;
        }

        .item-detail {
            color: #565f89;
            font-size: 11px;
            margin-left: auto;
        }

        .separator {
            padding: 4px 16px;
            font-size: 11px;
            color: #565f89;
            border-top: 1px solid #292e42;
        }

        .no-results {
            padding: 12px 16px;
            color: #565f89;
            font-size: 12px;
        }
    `;

    @state() private visible = false;
    @state() private kind: 'pick' | 'input' = 'pick';
    @state() private pickerId = 0;
    // The name of the field is not `title`: the element of the page already
    // has a title, and the two would fight over it.
    @state() private pickerTitle = '';
    @state() private placeHolder = '';
    @state() private prompt = '';
    @state() private value = '';
    @state() private password = false;
    @state() private canPickMany = false;
    @state() private matchOnDescription = true;
    @state() private matchOnDetail = true;
    @state() private items: QuickItem[] = [];
    // The list of the things is not there yet: the extension may need a
    // moment to gather it, and the user may press the key of the choice
    // before it arrives.
    @state() private itemsReady = false;
    @state() private query = '';
    @state() private selected = 0;
    @state() private checked = new Set<number>();
    @state() private error = '';

    @query('input') private inputEl!: HTMLInputElement;

    connectedCallback() {
        super.connectedCallback();
        window.addEventListener('vrutti-ipc', this.onIpc);
    }

    disconnectedCallback() {
        super.disconnectedCallback();
        window.removeEventListener('vrutti-ipc', this.onIpc);
    }

    protected firstUpdated() {
        this.focusTheInput();
    }

    // --- the messages of the core ----------------------------------------------

    private onIpc = (event: Event) => {
        const detail = (event as CustomEvent).detail;
        if (!detail || !detail.method) return;
        
        // IPC filtering: only handle quickinput-related messages
        if (!detail.method.startsWith('quickinput/')) return;

        if (detail.method === 'quickinput/show') {
            this.showPicker(detail.params || {});
        } else if (detail.method === 'quickinput/items') {
            this.setItems(detail.params || {});
        } else if (detail.method === 'quickinput/error') {
            this.setError(detail.params || {});
        }
    };

    private showPicker(params: any) {
        const kind = params.kind === 'input' ? 'input' : 'pick';
        this.kind = kind;
        this.pickerId = Number(params.id) || 0;
        this.pickerTitle = params.title || '';
        this.placeHolder = params.placeHolder || '';
        this.prompt = params.prompt || '';
        this.value = kind === 'input' ? (params.value || '') : '';
        this.password = kind === 'input' && params.password === true;
        this.canPickMany = kind === 'pick' && params.canPickMany === true;
        this.matchOnDescription = params.matchOnDescription !== false;
        this.matchOnDetail = params.matchOnDetail !== false;
        this.items = [];
        this.itemsReady = kind !== 'pick';
        this.query = '';
        this.selected = 0;
        this.checked = new Set<number>();
        this.error = '';
        this.visible = true;
        this.focusTheInput();
    }

    private setItems(params: any) {
        if (Number(params.id) !== this.pickerId) return;
        this.items = Array.isArray(params.items) ? params.items : [];
        this.itemsReady = true;
        this.selected = 0;
        this.focusTheInput();
    }

    private setError(params: any) {
        if (Number(params.id) !== this.pickerId) return;
        this.error = params.message || '';
    }

    private focusTheInput() {
        // The input is there after the drawing of the picker: the focus is
        // taken a moment later.
        setTimeout(() => {
            const input = this.inputEl;
            if (!input) return;
            input.focus();
            if (this.kind === 'input') {
                input.setSelectionRange(input.value.length, input.value.length);
            }
        }, 20);
    }

    // --- the list of the things ------------------------------------------------

    // The things that the text of the user leaves.
    private visibleItems(): QuickItem[] {
        const needle = this.query.trim().toLowerCase();
        if (!needle) return this.items;

        const matches = this.items.filter((item) => {
            if (item.type === 'separator') return false;
            if (item.alwaysShow) return true;
            const label = (item.label || '').toLowerCase();
            if (label.includes(needle)) return true;
            if (this.matchOnDescription &&
                (item.description || '').toLowerCase().includes(needle)) {
                return true;
            }
            if (this.matchOnDetail &&
                (item.detail || '').toLowerCase().includes(needle)) {
                return true;
            }
            return false;
        });

        // The lines between the things are only there when the list is
        // whole: a line without a thing under it is of no use.
        return matches;
    }

    // The things that may be chosen: the ones that are not a line.
    private selectableItems(): QuickItem[] {
        return this.visibleItems().filter((item) => item.type !== 'separator');
    }

    // --- the answer of the user ------------------------------------------------

    private answer(picked: number | number[] | null, text?: string) {
        const params: any = { id: this.pickerId };
        if (picked === null) {
            params.cancelled = true;
        } else if (Array.isArray(picked)) {
            params.picked = picked;
        } else {
            params.picked = picked;
        }
        if (text !== undefined) params.text = text;

        if ((window as any).sendIpcMessage) {
            (window as any).sendIpcMessage('quickinput/answer', JSON.stringify(params));
        } else {
            console.warn('[QuickInput] The bridge of the editor is not there');
        }

        this.visible = false;
        this.items = [];
        this.error = '';
    }

    private choose(item: QuickItem) {
        if (item.type === 'separator') return;
        if (item.handle === undefined || item.handle === null) return;
        this.answer(item.handle);
    }

    private toggle(item: QuickItem) {
        if (!this.canPickMany) {
            this.choose(item);
            return;
        }
        if (item.handle === undefined || item.handle === null) return;
        const next = new Set<number>(this.checked);
        if (next.has(item.handle)) {
            next.delete(item.handle);
        } else {
            next.add(item.handle);
        }
        this.checked = next;
    }

    private confirm() {
        if (this.kind === 'input') {
            this.answer(null, this.inputEl ? this.inputEl.value : '');
            return;
        }

        // The list of the things is not there yet: there is nothing to
        // choose, and the picker is not closed -- the user may press the key
        // again when the list arrives.
        if (!this.itemsReady) return;

        if (this.canPickMany) {
            const handles = Array.from(this.checked);
            this.answer(handles);
            return;
        }

        const selectable = this.selectableItems();
        const item = selectable[this.selected];
        if (!item) {
            // Nothing to choose: the picker is closed without a choice.
            this.answer(null);
            return;
        }
        this.answer(item.handle === undefined ? null : item.handle);
    }

    private cancel() {
        this.answer(null);
    }

    // --- the events of the user ------------------------------------------------

    private handleInput = (event: Event) => {
        this.query = (event.target as HTMLInputElement).value;
        this.selected = 0;
    };

    private handleKeydown = (event: KeyboardEvent) => {
        if (event.key === 'Escape') {
            event.preventDefault();
            this.cancel();
            return;
        }
        if (event.key === 'Enter') {
            event.preventDefault();
            this.confirm();
            return;
        }
        if (event.key === 'ArrowDown') {
            event.preventDefault();
            const selectable = this.selectableItems();
            this.selected = Math.min(this.selected + 1, Math.max(selectable.length - 1, 0));
            return;
        }
        if (event.key === 'ArrowUp') {
            event.preventDefault();
            this.selected = Math.max(this.selected - 1, 0);
            return;
        }
    };

    // --- the drawing -----------------------------------------------------------

    render() {
        if (!this.visible) return html``;

        const selectable = this.selectableItems();
        const current = selectable[this.selected];

        return html`
            <div class="overlay" @mousedown=${(event: MouseEvent) => {
                if (event.target === event.currentTarget) this.cancel();
            }}>
                <div class="palette">
                    ${this.pickerTitle ? html`<div class="title">${this.pickerTitle}</div>` : ''}
                    <div class="input-container">
                        <input
                            type=${this.password ? 'password' : 'text'}
                            placeholder=${this.placeHolder}
                            .value=${this.kind === 'input' ? this.value : this.query}
                            @input=${this.handleInput}
                            @keydown=${this.handleKeydown}
                        />
                        ${this.prompt ? html`<div class="prompt">${this.prompt}</div>` : ''}
                        ${this.error ? html`<div class="error">${this.error}</div>` : ''}
                    </div>
                    ${this.kind === 'pick' ? html`
                        <div class="results">
                            ${!this.itemsReady
                                ? html`<div class="no-results">Loading...</div>`
                                : ''}
                            ${this.itemsReady && this.visibleItems().length === 0
                                ? html`<div class="no-results">No matching results found.</div>`
                                : ''}
                            ${this.visibleItems().map((item) => {
                                if (item.type === 'separator') {
                                    return html`<div class="separator">${item.label || ''}</div>`;
                                }
                                const handle = item.handle;
                                const isChecked = handle !== undefined && this.checked.has(handle);
                                const isSelected = current === item;
                                return html`
                                    <div class="result-item ${isSelected ? 'selected' : ''} ${isChecked ? 'checked' : ''}"
                                         @click=${() => this.toggle(item)}
                                         @mouseenter=${() => {
                                             const index = selectable.indexOf(item);
                                             if (index >= 0) this.selected = index;
                                         }}>
                                        <span class="item-label">${isChecked ? '✓ ' : ''}${item.label || ''}</span>
                                        ${item.description
                                            ? html`<span class="item-description">${item.description}</span>`
                                            : ''}
                                        ${item.detail ? html`<span class="item-detail">${item.detail}</span>` : ''}
                                    </div>
                                `;
                            })}
                        </div>
                    ` : ''}
                </div>
            </div>
        `;
    }
}
