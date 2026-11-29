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

    // The words of the page.
    if (msg.method === 'webview/setHtml' && msg.params.id === this.webviewId) {
      this._html = this.withBridge(String(msg.params.html ?? ''));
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
    return html`
      <iframe
        sandbox="allow-scripts allow-forms allow-same-origin allow-downloads"
        srcdoc=${this._html}
      ></iframe>
    `;
  }
}
