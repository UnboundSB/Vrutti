import { LitElement, css, html } from 'lit';
import { customElement, property, query, state } from 'lit/decorators.js';

// The script that every webview of an extension gets.
//
// An extension that shows a page of its own asks the editor for the
// bridge with `acquireVsCodeApi()`. Without it the page of the extension
// breaks at the first line, and no extension would work.
//
// The bridge of the editor is the same for every extension: the page
// sends the message to the parent, the parent gives it to the core, and
// the core gives it to the extension.
const PRELOAD_SCRIPT = `
<script>
(function() {
  var state = undefined;
  var api = {
    postMessage: function(message) {
      window.parent.postMessage({ __vruttiWebview: true, message: message }, '*');
    },
    getState: function() { return state; },
    setState: function(value) { state = value; return value; }
  };
  window.acquireVsCodeApi = function() { return api; };
})();
</script>
`;

// The rules of the page of an extension.
//
// The page of an extension is a stranger's page: it is drawn by the code of
// an extension, and it is put into the page of the editor. The rules say
// what it may not do:
//
//   * it may not reach the network. The rules of the reference editor are the
//     same: a webview talks to its extension and to nothing else,
//   * it may not load a program from somewhere else,
//   * it may not put a form that sends something away.
//
// The scripts of the page have to be inside the page itself: a script that
// comes from the network would be a program of a stranger that runs with the
// name of the editor.
const CONTENT_SECURITY_POLICY = [
  "default-src 'none'",
  "img-src https: data: blob:",
  "media-src https: data: blob:",
  "font-src https: data:",
  "style-src 'unsafe-inline'",
  "script-src 'unsafe-inline'",
  "connect-src 'none'",
  "frame-src 'none'",
  "object-src 'none'",
  "base-uri 'none'",
  "form-action 'none'",
].join('; ');

@customElement('vrutti-webview')
export class VruttiWebview extends LitElement {
  @property({ type: String })
  webviewId: string = '';

  @property({ type: String })
  viewId: string = '';

  @query('iframe')
  private iframe!: HTMLIFrameElement;

  // The words of the page, as the extension wrote them.
  @state()
  private _html: string = '';

  // Whether the view has been asked for already.
  private _resolved: boolean = false;

  static styles = css`
    :host {
      display: block;
      width: 100%;
      height: 100%;
      background-color: var(--vrutti-bg, #1e1e1e);
      color: var(--vrutti-text, #cccccc);
    }
    iframe {
      width: 100%;
      height: 100%;
      border: none;
      background-color: transparent;
    }
  `;

  connectedCallback() {
    super.connectedCallback();
    window.addEventListener('vrutti-ipc', this.handleIpc as EventListener);
    window.addEventListener('message', this.handleIframeMessage as EventListener);

    this.resolveView();
  }

  disconnectedCallback() {
    super.disconnectedCallback();
    window.removeEventListener('vrutti-ipc', this.handleIpc as EventListener);
    window.removeEventListener('message', this.handleIframeMessage as EventListener);
  }

  // Asks the core for the words of the view.
  //
  // The core asks the extension that gives the view, and the words come
  // on their own. A view that no extension gives is not an error: the core
  // says so in the page, and the rest of the editor carries on.
  private resolveView() {
    if (this._resolved) return;
    if (!this.viewId) return;
    this._resolved = true;

    if (!this.webviewId) {
      this.webviewId = `webview_${Date.now()}_${Math.random().toString(36).substr(2, 9)}`;
    }

    if ((window as any).sendIpcMessage) {
      (window as any).sendIpcMessage('webviewView/resolve', JSON.stringify({
        viewId: this.viewId,
        webviewId: this.webviewId
      }));
    }
  }

  private handleIpc = (e: CustomEvent) => {
    const msg = e.detail;
    if (!msg || !msg.params) return;
    
    // IPC filtering: only handle webview-related messages
    if (!msg.method?.startsWith('webview/')) return;

    // The words of the page.
    if (msg.method === 'webview/setHtml' && msg.params.id === this.webviewId) {
      this._html = this.withRules(this.withBridge(String(msg.params.html ?? '')));
      return;
    }

    // A message of the extension for the page.
    if (msg.method === 'webview/postMessage' && msg.params.id === this.webviewId) {
      this.deliverToPage(String(msg.params.message ?? ''));
    }
  };

  // The words of the page, with the bridge of the editor at the top.
  private withBridge(html: string): string {
    if (!html) return html;
    const head = /<head[^>]*>/i.exec(html);
    if (head) {
      const at = head.index + head[0].length;
      return html.slice(0, at) + PRELOAD_SCRIPT + html.slice(at);
    }
    return PRELOAD_SCRIPT + html;
  }

  // The words of the page, with the rules of the page in them.
  //
  // The rules are put into the page itself, because a page that is put into
  // the page of the editor with `srcdoc` has no address of its own that
  // could carry them.
  private withRules(html: string): string {
    if (!html) return html;
    const meta = `<meta http-equiv="Content-Security-Policy" content="${CONTENT_SECURITY_POLICY}">`;
    const head = /<head[^>]*>/i.exec(html);
    if (head) {
      const at = head.index + head[0].length;
      return html.slice(0, at) + meta + html.slice(at);
    }
    return meta + html;
  }

  // Gives a message of the extension to the page.
  //
  // The extension sends the message as a text of JSON: the page of the
  // extension gets the words of it.
  private deliverToPage(message: string) {
    if (!this.iframe || !this.iframe.contentWindow) return;
    let data: unknown = message;
    try {
      data = JSON.parse(message);
    } catch (e) {
      // A message that is not JSON is given as it is.
    }
    this.iframe.contentWindow.postMessage(data, '*');
  }

  private handleIframeMessage = (e: MessageEvent) => {
    // Only the messages of our own page are carried over.
    if (e.source !== this.iframe?.contentWindow) return;

    const detail = e.data as any;
    if (!detail || detail.__vruttiWebview !== true) return;

    if ((window as any).sendIpcMessage) {
      (window as any).sendIpcMessage('webview/receiveMessage', JSON.stringify({
        id: this.webviewId,
        message: detail.message
      }));
    }
  };

  render() {
    // The sandbox of the page of an extension.
    //
    // The flag "allow-same-origin" is not there, and it is the flag that
    // matters. A page that is put into the page of the editor with
    // "srcdoc" has the origin of the editor, and with "allow-scripts" as
    // well it could take the sandbox off itself and reach the whole of the
    // page: the files of the user, the commands, the terminal. Without the
    // flag the page has an origin of its own that belongs to nobody, and it
    // cannot reach the page of the editor at all.
    //
    // The bridge of the editor still works: a page may send a message to its
    // parent whatever the origin of it is.
    return html`
      <iframe
        sandbox="allow-scripts allow-forms allow-downloads allow-popups"
        srcdoc=${this._html}
      ></iframe>
    `;
  }
}
