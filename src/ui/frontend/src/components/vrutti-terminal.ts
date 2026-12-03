import { LitElement, css, html } from 'lit';
import { customElement, property, query } from 'lit/decorators.js';
import { Terminal, ITheme } from 'xterm';
import { FitAddon } from 'xterm-addon-fit';
import { xtermStyles } from './xterm-styles';
import { readAnswer } from '../core/bridge';

/**
 * The colours of the terminal, as the theme of the editor gives them.
 *
 * The core builds the palette of the terminal out of the theme that the
 * user has chosen, and hands it to the page as the CSS variables
 * `--vrutti-terminal-*`. The terminal reads them, so that the terminal is
 * drawn in the colours of the theme instead of the colours of the editor.
 */
function readTerminalTheme(): ITheme {
  const root = getComputedStyle(document.documentElement);
  const read = (name: string, fallback: string): string => {
    const value = root.getPropertyValue(name).trim();
    return value.length > 0 ? value : fallback;
  };

  return {
    background: read('--vrutti-terminal-bg', 'transparent'),
    foreground: read('--vrutti-terminal-fg', '#e4f0fb'),
    cursor: read('--vrutti-terminal-cursor', '#58a6ff'),
    cursorAccent: read('--vrutti-terminal-cursor-fg', '#0f111a'),
    selectionBackground: read('--vrutti-terminal-selection', 'rgba(88, 166, 255, 0.3)'),
    black: read('--vrutti-terminal-ansi-black', '#484f58'),
    red: read('--vrutti-terminal-ansi-red', '#ff7b72'),
    green: read('--vrutti-terminal-ansi-green', '#3fb950'),
    yellow: read('--vrutti-terminal-ansi-yellow', '#d29922'),
    blue: read('--vrutti-terminal-ansi-blue', '#58a6ff'),
    magenta: read('--vrutti-terminal-ansi-magenta', '#bc8cff'),
    cyan: read('--vrutti-terminal-ansi-cyan', '#39c5cf'),
    white: read('--vrutti-terminal-ansi-white', '#b1bac4'),
    brightBlack: read('--vrutti-terminal-ansi-bright-black', '#6e7681'),
    brightRed: read('--vrutti-terminal-ansi-bright-red', '#ffa198'),
    brightGreen: read('--vrutti-terminal-ansi-bright-green', '#56d364'),
    brightYellow: read('--vrutti-terminal-ansi-bright-yellow', '#e3b341'),
    brightBlue: read('--vrutti-terminal-ansi-bright-blue', '#79c0ff'),
    brightMagenta: read('--vrutti-terminal-ansi-bright-magenta', '#d2a8ff'),
    brightCyan: read('--vrutti-terminal-ansi-bright-cyan', '#56d4dd'),
    brightWhite: read('--vrutti-terminal-ansi-bright-white', '#ffffff'),
  };
}

@customElement('vrutti-terminal')
export class VruttiTerminal extends LitElement {
  @property({ type: String })
  terminalId!: string;

  private terminal!: Terminal;
  private fitAddon!: FitAddon;

  @query('#terminal-container')
  private container!: HTMLElement;

  static styles = [xtermStyles, css`
    :host {
      display: flex;
      width: 100%;
      height: 100%;
      background: var(--vrutti-terminal-bg, rgba(13, 17, 23, 0.8));
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      flex-direction: column;
      border-top: 1px solid var(--vrutti-terminal-border, rgba(255, 255, 255, 0.08));
      box-shadow: 0 -4px 24px rgba(0, 0, 0, 0.4);
    }
    
    .panel-tabs {
      height: 35px;
      background: transparent;
      display: flex;
      align-items: flex-end;
      padding: 0 16px;
      font-size: 11px;
      text-transform: uppercase;
      font-weight: 500;
      letter-spacing: 0.5px;
      user-select: none;
    }
    
    .tab {
      padding: 8px 12px;
      color: rgba(255, 255, 255, 0.5);
      cursor: pointer;
      border-bottom: 1px solid transparent;
      transition: color 0.1s, border-color 0.1s;
    }
    
    .tab:hover {
      color: rgba(255, 255, 255, 0.8);
    }
    
    .tab.active {
      color: var(--vrutti-terminal-cursor, #82aaff);
      border-bottom: 1px solid var(--vrutti-terminal-cursor, #82aaff);
    }

    .panel-actions {
      margin-left: auto;
      display: flex;
      align-items: center;
      padding-bottom: 8px;
    }
    
    .panel-actions button {
      background: none;
      border: none;
      color: rgba(255, 255, 255, 0.5);
      cursor: pointer;
      padding: 0 4px;
    }
    
    .panel-actions button:hover {
      color: #fff;
    }

    #terminal-container {
      flex: 1;
      padding: 8px;
      overflow: hidden;
      min-height: 0;
    }

    /* Customize xterm scrollbar for better appearance */
    .xterm-viewport::-webkit-scrollbar {
      width: 10px;
    }
    .xterm-viewport::-webkit-scrollbar-track {
      background: transparent;
    }
    .xterm-viewport::-webkit-scrollbar-thumb {
      background: rgba(255, 255, 255, 0.1);
      border-radius: 5px;
    }
    .xterm-viewport::-webkit-scrollbar-thumb:hover {
      background: rgba(255, 255, 255, 0.2);
    }
  `];

  async connectedCallback() {
    super.connectedCallback();
    
    // Initialize terminal on next tick to ensure DOM is ready
    setTimeout(() => this.initTerminal(), 0);
    
    window.addEventListener('resize', this.handleResize);

    // The theme of the editor is the theme of the terminal.
    //
    // The user may change the theme while the terminal is open: the colours
    // of the terminal are then the colours of the new theme.
    window.addEventListener('theme-loaded', this.handleThemeChanged);
    
    let outputBuffer: Uint8Array[] = [];
    let isFlushPending = false;
    
    const flushOutput = () => {
      if (outputBuffer.length > 0 && this.terminal) {
        // Calculate total size
        let totalLen = 0;
        for (const buf of outputBuffer) totalLen += buf.length;
        
        // Combine into one array for faster write
        const merged = new Uint8Array(totalLen);
        let offset = 0;
        for (const buf of outputBuffer) {
          merged.set(buf, offset);
          offset += buf.length;
        }
        
        this.terminal.write(merged);
        outputBuffer = [];
      }
      isFlushPending = false;
    };

    const handleTerminalOutput = (e: Event) => {
      const detail = (e as CustomEvent).detail;
      if (detail.id === this.terminalId && this.terminal) {
        try {
          const binString = atob(detail.data);
          const bytes = new Uint8Array(binString.length);
          for (let i = 0; i < binString.length; i++) {
            bytes[i] = binString.charCodeAt(i);
          }
          outputBuffer.push(bytes);
          
          if (!isFlushPending) {
            isFlushPending = true;
            requestAnimationFrame(flushOutput);
          }
        } catch (err) {
            console.error('[Terminal] Failed to parse terminal output payload:', err);
        }
      }
    };
    this.addEventListener('disconnected', () => {
      window.removeEventListener('terminal-output', handleTerminalOutput);
    });
    window.addEventListener('terminal-output', handleTerminalOutput);

    // Provide a global router for backend to call
    if (!(window as any).vruttiTerminalOutput) {
      (window as any).vruttiTerminalOutput = (id: string, b64: string) => {
        window.dispatchEvent(new CustomEvent('terminal-output', {
          detail: { id, data: b64 }
        }));
      };
    }
  }

  disconnectedCallback() {
    super.disconnectedCallback();
    this.dispatchEvent(new Event('disconnected'));
    window.removeEventListener('resize', this.handleResize);
    window.removeEventListener('theme-loaded', this.handleThemeChanged);
    if (this.terminal) {
      this.terminal.dispose();
    }
    if ((window as any).vruttiTerminalClose) {
      (window as any).vruttiTerminalClose(this.terminalId).catch(console.error);
    }
  }

  // Puts the colours of the new theme on the terminal.
  private handleThemeChanged = () => {
    if (!this.terminal) return;
    this.terminal.options.theme = readTerminalTheme();
  };

  private async initTerminal() {
    this.terminal = new Terminal({
      theme: readTerminalTheme(),
      fontFamily: "'Fira Code', 'Cascadia Code', Consolas, monospace",
      fontSize: 13,
      fontWeight: '500',
      cursorBlink: true,
      allowTransparency: true,
      windowsMode: true,
      scrollback: 1000
    });

    this.fitAddon = new FitAddon();
    this.terminal.loadAddon(this.fitAddon);
    
    this.terminal.open(this.container);
    try {
      this.fitAddon.fit();
    } catch (e) {
      // The panel may have no size yet. The terminal is fitted again when
      // the panel is shown.
    }

    // Send input to backend
    this.terminal.onData((data) => {
      this.sendInput(data);
    });

    // Notify backend of initial size
    await this.reportSize();

    // Init backend terminal
    if ((window as any).vruttiTerminalInit) {
      let cwd = (window as any).currentWorkspace || '';
      if (cwd.startsWith('file:///')) cwd = cwd.substring(8);
      else if (cwd.startsWith('file://')) cwd = cwd.substring(7);

      try {
        const answer = await (window as any).vruttiTerminalInit(this.terminalId, cwd);
        const result = readAnswer(answer);
        if (result && result.ok === false) {
          // The shell did not start. The reason is written into the
          // terminal, so that the user knows why it stays empty instead of
          // waiting for a shell that will never come.
          this.terminal.write(
            `\r\n\x1b[31mThe shell did not start: ${result.error || 'the reason is not known'}\x1b[0m\r\n`);
          return;
        }
        this.dispatchEvent(new CustomEvent('terminal-ready', { detail: { id: this.terminalId }, bubbles: true, composed: true }));
      } catch (e) {
        console.error('Failed to start the terminal', e);
        this.terminal.write(`\r\n\x1b[31mThe shell did not start: ${String(e)}\x1b[0m\r\n`);
      }
    }
  }

  private handleResize = () => {
    if (this.fitAddon) {
      this.fitAddon.fit();
      this.reportSize();
    }
  };

  // Puts the cursor in the terminal.
  //
  // The panel asks for this when the user comes back to the terminal: the
  // keys have to go to the shell, and not to the page.
  public focusTerminal() {
    try {
      this.terminal?.focus();
    } catch (e) {
      // A terminal that is not ready cannot take the focus.
    }
  }

  // Wipes the screen of the terminal.
  //
  // The words on the screen are taken away and the cursor goes back to the
  // first place of it. The shell keeps on running and is not asked anything:
  // the shell has no screen of its own, and a key that is sent to it would
  // land in the command that the user is writing.
  public clear() {
    try {
      this.terminal?.write('\x1b[3J\x1b[2J\x1b[H');
    } catch (e) {
      // A terminal that is not ready cannot be wiped.
    }
  }

  // Sends keys to the shell.
  //
  // The keys are the text of the user, and the text may hold any letter of
  // any alphabet. `btoa` alone throws on a letter above U+00FF, so the text
  // is written into bytes of UTF-8 first, and the bytes are what is carried
  // as base64. The core writes the bytes into the shell as they are.
  private sendInput(data: string) {
    if ((window as any).vruttiTerminalInput) {
      try {
        const bytes = new TextEncoder().encode(data);
        let binary = '';
        for (const byte of bytes) binary += String.fromCharCode(byte);
        (window as any).vruttiTerminalInput(this.terminalId, btoa(binary));
      } catch (e) {
        console.error('Failed to send terminal input', e);
      }
    }
  }

  private async reportSize() {
    if (this.terminal && (window as any).vruttiTerminalResize) {
      try {
        await (window as any).vruttiTerminalResize(this.terminalId, this.terminal.cols, this.terminal.rows);
      } catch (e) {
        console.error('Failed to report terminal size', e);
      }
    }
  }

  render() {
    return html`
      <div id="terminal-container"></div>
    `;
  }
}
