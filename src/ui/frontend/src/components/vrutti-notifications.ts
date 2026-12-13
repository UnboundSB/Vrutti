// The news that reaches the page is shown here.
//
// The core writes the messages of the extensions to the page, and the
// errors of the extensions with them. Nothing listened for either of them,
// so an extension that had something to say looked silent, and an
// extension that crashed looked idle. The toasts are drawn in the corner
// of the page, and they go away by themselves.
//
// The buttons that a message may carry are not drawn yet: the core has no
// way of carrying the answer of the user back to the extension. A button
// that does nothing is worse than no button, so the message is shown
// alone. The answer that comes back from the page is the work that brings
// the buttons back.

import { LitElement, html, css } from 'lit';
import { customElement, state } from 'lit/decorators.js';

interface Toast {
    id: number;
    severity: 'error' | 'warning' | 'info';
    message: string;
}

// The severities of the core: 1 is an error, 2 is a warning, 3 is news.
const SEVERITY_ERROR = 1;
const SEVERITY_WARNING = 2;

// The most toasts that are shown at once. An extension that talks without
// end must not cover the page with them; the oldest one goes first.
const MAX_TOASTS = 5;

// The time a toast stays, in milliseconds.
const TOAST_MS = 6000;

@customElement('vrutti-notifications')
export class VruttiNotifications extends LitElement {
    @state() private toasts: Toast[] = [];
    private nextId = 1;
    private timers = new Map<number, ReturnType<typeof setTimeout>>();

    static styles = css`
        :host {
            position: fixed;
            right: 16px;
            bottom: 40px; /* the bar of the status lies under the corner */
            z-index: 99999;
            display: flex;
            flex-direction: column;
            gap: 8px;
            align-items: flex-end;
            pointer-events: none;
            font-family: var(--vrutti-font, sans-serif);
        }
        .toast {
            pointer-events: auto;
            background: var(--vrutti-surface, #1a1b26);
            border: 1px solid var(--vrutti-surface-border, #1f2335);
            border-left: 3px solid var(--vrutti-accent, #7aa2f7);
            border-radius: 4px;
            padding: 10px 14px;
            max-width: 420px;
            color: var(--vrutti-text-bright, #c0caf5);
            font-size: 12px;
            white-space: pre-wrap;
            word-break: break-word;
            box-shadow: 0 8px 24px rgba(0,0,0,0.45);
            cursor: default;
        }
        .toast.error { border-left-color: #e81123; }
        .toast.warning { border-left-color: #e0af68; }
    `;

    connectedCallback() {
        super.connectedCallback();
        window.addEventListener('vrutti-ipc', this.handleIpc as EventListener);
    }

    disconnectedCallback() {
        super.disconnectedCallback();
        window.removeEventListener('vrutti-ipc', this.handleIpc as EventListener);
        for (const timer of this.timers.values()) clearTimeout(timer);
        this.timers.clear();
    }

    private handleIpc = (e: CustomEvent) => {
        const msg = e.detail;
        if (!msg || !msg.method) return;

        if (msg.method === 'window/showMessage') {
            // The message of an extension: the severity, the words, and the
            // commands that it offers. The commands are not drawn yet; see
            // the note at the top of the file.
            const params = msg.params || {};
            const message = typeof params.message === 'string' ? params.message : '';
            if (!message) return;
            const severity = params.severity === SEVERITY_ERROR ? 'error'
                : params.severity === SEVERITY_WARNING ? 'warning' : 'info';
            this.show(severity, message);
        } else if (msg.method === 'extensions/unexpected-error') {
            // An extension reported an error of its own. The reason is
            // shown, so that the extension does not look idle.
            const params = msg.params || {};
            const message = typeof params.message === 'string' ? params.message : '';
            if (!message) return;
            this.show('error', message);
        }
    };

    private show(severity: Toast['severity'], message: string) {
        const id = this.nextId++;
        this.toasts = [...this.toasts.slice(-(MAX_TOASTS - 1)), { id, severity, message }];
        const timer = setTimeout(() => this.dismiss(id), TOAST_MS);
        this.timers.set(id, timer);
    }

    private dismiss(id: number) {
        const timer = this.timers.get(id);
        if (timer) {
            clearTimeout(timer);
            this.timers.delete(id);
        }
        this.toasts = this.toasts.filter(t => t.id !== id);
    }

    render() {
        // The words of a message are drawn as the text of the page, and as
        // nothing else. A message of an extension never reaches the page as
        // the HTML of it.
        return html`
            ${this.toasts.map(t => html`
                <div class="toast ${t.severity}" @click=${() => this.dismiss(t.id)}>${t.message}</div>
            `)}
        `;
    }
}
