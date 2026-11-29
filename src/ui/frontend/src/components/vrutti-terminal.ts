import { LitElement, css, html } from 'lit';
import { customElement, property, query } from 'lit/decorators.js';
import { Terminal } from 'xterm';
import { FitAddon } from 'xterm-addon-fit';
import { xtermStyles } from './xterm-styles';
import { readAnswer } from '../core/bridge';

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
      background: rgba(13, 17, 23, 0.8);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      flex-direction: column;
      border-top: 1px solid rgba(255, 255, 255, 0.08);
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
      color: #82aaff;
      border-bottom: 1px solid #82aaff;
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
    if (this.terminal) {
      this.terminal.dispose();
    }
    if ((window as any).vruttiTerminalClose) {
      (window as any).vruttiTerminalClose(this.terminalId).catch(console.error);
    }
  }

  private async initTerminal() {
    this.terminal = new Terminal({
      theme: {
        background: 'transparent',
        foreground: '#e4f0fb',
        cursor: '#58a6ff',
        selectionBackground: 'rgba(88, 166, 255, 0.3)',
        black: '#484f58',
        red: '#ff7b72',
        green: '#3fb950',
        yellow: '#d29922',
        blue: '#58a6ff',
        magenta: '#bc8cff',
        cyan: '#39c5cf',
        white: '#b1bac4',
        brightBlack: '#6e7681',
        brightRed: '#ffa198',
        brightGreen: '#56d364',
        brightYellow: '#e3b341',
        brightBlue: '#79c0ff',
        brightMagenta: '#d2a8ff',
        brightCyan: '#56d4dd',
        brightWhite: '#ffffff'
      },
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
  private sendInput(data: string) {
    if ((window as any).vruttiTerminalInput) {
      try {
        (window as any).vruttiTerminalInput(this.terminalId, btoa(data));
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
