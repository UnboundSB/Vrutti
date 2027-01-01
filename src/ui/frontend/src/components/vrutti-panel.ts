import { LitElement, css, html } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';
import './vrutti-terminal-view';
import './vrutti-output-view';
import './vrutti-debug-console';
import './vrutti-webview';
import './vrutti-problems-view';
import { registry, PanelTabContribution } from '../core/Registry';

@customElement('vrutti-panel')
export class VruttiPanel extends LitElement {
  @state()
  private activePanelTab = 'TERMINAL';

  @state()
  private panelTabs: PanelTabContribution[] = [];

  // Whether the panel takes the whole place of the editor.
  //
  // The button of the panel says it, and the editor listens for it. The
  // panel itself does not move: the editor knows how much room the panel
  // has.
  @property({ type: Boolean })
  maximized = false;

  // The tabs that belong to the editor itself.
  //
  // The registry only holds the panels that an extension opens. The tabs of
  // the editor -- the terminal, the problems, the output, the console of
  // the debugger -- are always there. Before, the panel looked for its tab
  // in the registry alone, found nothing, and said "Panel not found" when
  // the terminal was opened.
  private static readonly BUILT_IN_TABS: PanelTabContribution[] = [
    { id: 'PROBLEMS', title: 'Problems', component: 'vrutti-problems-view', order: 1 },
    { id: 'OUTPUT', title: 'Output', component: 'vrutti-output-view', order: 2 },
    { id: 'DEBUG CONSOLE', title: 'Debug Console', component: 'vrutti-debug-console', order: 3 },
    { id: 'TERMINAL', title: 'Terminal', component: 'vrutti-terminal-view', order: 4 }
  ];

  @state()
  private outputChannels: string[] = ['System'];

  @state()
  private activeOutputChannel = 'System';

  connectedCallback() {
    super.connectedCallback();
    window.addEventListener('vrutti-ipc', this.handleIpc as EventListener);
    window.addEventListener('switch-to-debug-console', this.handleSwitchToDebugConsole as EventListener);
    registry.addEventListener('change', this.handleRegistryChange);
    this.updateFromRegistry();
  }

  disconnectedCallback() {
    super.disconnectedCallback();
    window.removeEventListener('vrutti-ipc', this.handleIpc as EventListener);
    window.removeEventListener('switch-to-debug-console', this.handleSwitchToDebugConsole as EventListener);
    registry.removeEventListener('change', this.handleRegistryChange);
  }

  private handleRegistryChange = (e: Event) => {
    const detail = (e as CustomEvent).detail;
    if (detail && detail.type === 'paneltabs') {
      this.updateFromRegistry();
    }
  };

  private updateFromRegistry() {
    // The tabs of the editor are always there. The panels that an extension
    // opens are added to them.
    const tabs = [...VruttiPanel.BUILT_IN_TABS];
    for (const tab of this.registryTabs()) {
      if (tabs.some(known => known.id === tab.id)) continue;
      tabs.push(tab);
    }
    this.panelTabs = tabs;
  }

  private registryTabs(): PanelTabContribution[] {
    try {
      return registry.getPanelTabs() || [];
    } catch {
      return [];
    }
  }

  private handleSwitchToDebugConsole = () => {
    this.activePanelTab = 'DEBUG CONSOLE';
  };

  private focusActiveTerminal() {
    const terminal = this.renderRoot.querySelector('vrutti-terminal-view') as any;
    if (terminal && terminal.focusTerminal) {
      terminal.focusTerminal();
    }
  }

  private handleIpc = (e: Event) => {
    const msg = (e as CustomEvent).detail;
    
    // IPC message filtering: only process webview-related messages
    // Early return for irrelevant messages to avoid unnecessary processing
    if (!msg || !msg.method || !msg.method.startsWith('webview/')) {
      return;
    }
    
    if (msg.method === 'webview/createPanel') {
      const panel = msg.params;
      registry.registerPanelTab({
        id: panel.id,
        title: panel.title || 'Webview',
        component: 'vrutti-webview'
      });
      this.activePanelTab = panel.id;
    } else if (msg && msg.method === 'webview/dispose') {
      registry.removePanelTab(msg.params.id);
      if (this.activePanelTab === msg.params.id) {
        this.activePanelTab = 'TERMINAL';
      }
    }
  };

  static styles = css`
    :host {
      display: flex;
      flex-direction: column;
      width: 100%;
      height: 100%;
      background: var(--vrutti-surface, #1a1b26);
      border-top: 1px solid var(--vrutti-surface-border, #1f2335);
      position: relative;
      min-width: 0;
      overflow: hidden;
    }
    
    .panel-header {
      display: flex;
      align-items: center;
      height: 35px;
      padding: 0 8px;
      user-select: none;
      min-width: 0;
      flex: 0 0 auto;
    }
    .panel-tabs {
      display: flex;
      align-items: center;
      min-width: 0;
      overflow-x: auto;
      overflow-y: hidden;
      scrollbar-width: none;
    }
    .panel-tabs::-webkit-scrollbar {
      display: none;
    }
    .panel-top-tab {
      padding: 0 10px;
      font-size: 11px;
      text-transform: uppercase;
      font-weight: 500;
      color: var(--vrutti-text, #717cb4);
      cursor: pointer;
      display: flex;
      align-items: center;
      height: 100%;
      border-bottom: 1px solid transparent;
      margin-right: 8px;
      white-space: nowrap;
    }
    .panel-top-tab:hover {
      color: var(--vrutti-text-bright, #a9b1d6);
    }
    .panel-top-tab.active {
      color: var(--vrutti-text-bright, #c0caf5);
      border-bottom: 1px solid var(--vrutti-accent, #7aa2f7);
    }
    .panel-header-actions {
      display: flex;
      align-items: center;
      flex: 0 0 auto;
      margin-left: 8px;
    }
    .panel-header-actions button {
      background: transparent;
      border: none;
      color: var(--vrutti-text, #717cb4);
      cursor: pointer;
      padding: 4px;
      border-radius: 4px;
      display: flex;
      align-items: center;
      justify-content: center;
      margin-left: 4px;
    }
    .panel-header-actions button:hover {
      background: var(--vrutti-surface-border, #292e42);
      color: var(--vrutti-text-bright, #c0caf5);
    }
    
    .panel-body {
      display: flex;
      flex: 1;
      overflow: hidden;
      min-width: 0;
      background: var(--vrutti-bg, #1a1b26);
    }
    /* The body of the panel takes the room that is left. */
    .panel-content {
      display: flex;
      flex: 1;
      min-height: 0;
      min-width: 0;
      overflow: hidden;
      background: var(--vrutti-bg, #1a1b26);
    }
    .panel-content > * {
      flex: 1;
      min-width: 0;
      min-height: 0;
    }
  `;

  // The body of a tab of the panel.
  //
  // The name of a component is not drawn as it is: a name that came from
  // outside would be a way to put a program of a stranger into the page of
  // the editor. Only the names that are known here are drawn.
  private panelBody(tab: PanelTabContribution) {
    switch (tab.component) {
      case 'vrutti-webview':
        return html`<div style="flex: 1; display: flex; flex-direction: column; background: var(--vscode-editor-background, #1a1b26);">
          <vrutti-webview .webviewId=${this.activePanelTab}></vrutti-webview>
        </div>`;
      case 'vrutti-output-view':
        return html`<vrutti-output-view .channel=${this.activeOutputChannel}></vrutti-output-view>`;
      case 'vrutti-problems-view':
        return html`<vrutti-problems-view></vrutti-problems-view>`;
      case 'vrutti-debug-console':
        return html`<vrutti-debug-console></vrutti-debug-console>`;
      case 'vrutti-terminal-view':
        return html`<vrutti-terminal-view></vrutti-terminal-view>`;
      default:
        return html`<div style="flex: 1; display: flex; align-items: center; justify-content: center; color: #717cb4; font-size: 13px;">
          ${tab.title} panel not yet implemented.
        </div>`;
    }
  }

  render() {
    return html`
      <div class="panel-header">
        <div class="panel-tabs">
          ${this.panelTabs.map(tab => html`
            <div class="panel-top-tab ${this.activePanelTab === tab.id ? 'active' : ''}" @click=${() => {
              this.activePanelTab = tab.id;
              if (tab.id === 'TERMINAL') {
                this.focusActiveTerminal();
              }
            }}>${tab.title.toUpperCase()}</div>
          `)}
        </div>
        <div style="flex: 1; min-width: 8px;"></div>
        ${this.activePanelTab === 'OUTPUT' ? html`
          <div class="output-channel-selector">
            <select @change=${(e: Event) => this.activeOutputChannel = (e.target as HTMLSelectElement).value}>
              ${this.outputChannels.map(c => html`
                <option value="${c}" ?selected=${this.activeOutputChannel === c}>${c}</option>
              `)}
            </select>
          </div>
        ` : this.activePanelTab === 'DEBUG CONSOLE' ? html`
          <div class="output-channel-selector" style="margin-right: 12px; display: flex; align-items: center; gap: 8px;">
            <select style="background: #1a1b26; color: #a9b1d6; border: 1px solid #1f2335; padding: 2px 6px; border-radius: 4px; font-size: 11px; outline: none; cursor: pointer;">
              <option value="node">Node.js - Extension Host</option>
              <option value="cpp">C++ (gdb) - vrutti</option>
            </select>
            <select style="background: #1a1b26; color: #a9b1d6; border: 1px solid #1f2335; padding: 2px 6px; border-radius: 4px; font-size: 11px; outline: none; cursor: pointer;">
              <option value="t1">Thread 1 (Main)</option>
              <option value="t2">Thread 2 (Worker)</option>
            </select>
          </div>
        ` : ''}
        <div class="panel-header-actions">
          <button title="${this.maximized ? 'Restore Panel Size' : 'Maximize Panel'}"
                  class="${this.maximized ? 'active' : ''}"
                  @click=${() => this.dispatchEvent(new CustomEvent('maximize-panel', {
                    detail: { maximized: !this.maximized },
                    bubbles: true,
                    composed: true
                  }))}>
            ${this.maximized ? html`
              <svg viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M2 2h5v1.5H3.5V7H2V2Zm12 0v5h-1.5V3.5H9V2h5ZM2 14V9h1.5v3.5H7V14H2Zm12 0H9v-1.5h3.5V9H14v5Z"/></svg>
            ` : html`
              <svg viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M3 3h10v10H3V3zm1-1a1 1 0 0 0-1 1v10a1 1 0 0 0 1 1h10a1 1 0 0 0 1-1V3a1 1 0 0 0-1-1H4z"/></svg>
            `}
          </button>
          <button title="Close Panel" @click=${() => this.dispatchEvent(new Event('close-panel', { bubbles: true, composed: true }))}>
            <svg viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M4.28 3.22a.75.75 0 0 0-1.06 1.06L6.94 8l-3.72 3.72a.75.75 0 1 0 1.06 1.06L8 9.06l3.72 3.72a.75.75 0 1 0 1.06-1.06L9.06 8l3.72-3.72a.75.75 0 0 0-1.06-1.06L8 6.94 4.28 3.22Z"/></svg>
          </button>
        </div>
      </div>
      
      <div class="panel-content">
        ${(() => {
          const tab = this.panelTabs.find(p => p.id === this.activePanelTab);
          if (!tab) return html`<div style="flex: 1; display: flex; align-items: center; justify-content: center; color: #717cb4; font-size: 13px;">Panel not found.</div>`;
          return this.panelBody(tab);
        })()}
      </div>
    `;
  }
}
