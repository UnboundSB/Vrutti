import { LitElement, html, css, TemplateResult } from 'lit';
import { customElement, state } from 'lit/decorators.js';
import './vrutti-editor';
import './vrutti-diff-editor';
import { globalHoverStyle } from '../shared-styles';
import { registry } from '../core/Registry';
import { notifyInPage } from '../core/dialogs';

type PaneId = string;

export type LayoutNode = SplitNode | LeafNode;

export interface SplitNode {
    type: 'split';
    id: PaneId;
    direction: 'horizontal' | 'vertical';
    ratio: number; // 0.0 to 1.0
    first: LayoutNode;
    second: LayoutNode;
}

export interface LeafNode {
    type: 'leaf';
    id: PaneId;
    tabs: string[]; // array of file paths
    activeTab: string | null;
}

function generateId(): string {
    return Math.random().toString(36).substring(2, 9);
}

@customElement('vrutti-editor-layout')
export class VruttiEditorLayout extends LitElement {
    static styles = [globalHoverStyle, css`
        :host {
            display: flex;
            width: 100%;
            height: 100%;
            overflow: hidden;
            background: var(--vrutti-bg);
            color: var(--vrutti-text);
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

        .split-container {
            display: flex;
            width: 100%;
            height: 100%;
            flex: 1 1 0%;
            overflow: hidden;
            min-height: 0;
            min-width: 0;
        }

        .split-container.horizontal {
            flex-direction: row;
        }

        .split-container.vertical {
            flex-direction: column;
        }

        .split-pane {
            display: flex;
            flex-direction: column;
            overflow: hidden;
            min-height: 0;
            min-width: 0;
        }

        .sash {
            background: var(--vrutti-surface-border, #2a2e42);
            z-index: 10;
            transition: background 0.2s;
        }

        .sash:hover, .sash.active {
            background: var(--vrutti-accent, #7aa2f7);
        }

        .horizontal > .sash {
            width: 4px;
            cursor: col-resize;
            height: 100%;
        }

        .vertical > .sash {
            height: 4px;
            cursor: row-resize;
            width: 100%;
        }

        .leaf-container {
            display: flex;
            flex-direction: column;
            width: 100%;
            height: 100%;
            flex: 1 1 0%;
            background: var(--vrutti-bg);
            min-height: 0;
            min-width: 0;
            overflow: hidden;
        }

        .tabs-header {
            display: flex;
            background: var(--vrutti-surface);
            height: 35px;
            min-height: 35px;
            border-bottom: 1px solid var(--vrutti-surface-border);
            align-items: center;
            overflow-x: auto;
            overflow-y: hidden;
        }

        .tab {
            display: flex;
            align-items: center;
            height: 100%;
            padding: 0 12px;
            cursor: pointer;
            border-right: 1px solid var(--vrutti-surface-border);
            background: var(--vrutti-surface);
            color: var(--vrutti-text);
            font-size: 13px;
            user-select: none;
            min-width: 80px;
            max-width: 200px;
            flex-shrink: 0;
        }

        .tab:hover {
            background: var(--vrutti-surface-border);
        }

        .tab.active {
            background: var(--vrutti-bg);
            color: var(--vrutti-text-bright);
            border-top: 2px solid var(--vrutti-accent);
        }

        .tab-title {
            flex: 1;
            white-space: nowrap;
            overflow: hidden;
            text-overflow: ellipsis;
        }

        .tab-close {
            margin-left: 8px;
            opacity: 0;
            width: 16px;
            height: 16px;
            display: flex;
            align-items: center;
            justify-content: center;
            border-radius: 4px;
        }

        .tab:hover .tab-close {
            opacity: 1;
        }

        .tab-close:hover {
            background: #f7768e;
            color: white;
        }

        .pane-actions {
            display: flex;
            margin-left: auto;
            padding: 0 8px;
        }

        .pane-action {
            background: none;
            border: none;
            color: var(--vrutti-text);
            cursor: pointer;
            padding: 4px;
            margin-left: 4px;
            border-radius: 4px;
            display: flex;
            align-items: center;
            justify-content: center;
        }

        .pane-action:hover {
            background: var(--vrutti-surface-border);
            color: var(--vrutti-text-bright);
        }

        .editor-area {
            flex: 1 1 0%;
            position: relative;
            overflow: hidden;
            display: flex;
            min-width: 0;
            min-height: 0;
        }

        .welcome {
            position: relative;
            display: flex;
            flex-direction: column;
            align-items: center;
            gap: 10px;
            color: var(--vrutti-text);
            z-index: 1;
            padding: 20px;
        }
        .welcome-logo {
            width: 128px;
            height: 128px;
            object-fit: contain;
            opacity: 0.9;
        }
        .welcome-title {
            font-size: 22px;
            font-weight: 300;
            color: var(--vrutti-text-bright, #ffffff);
        }
        .welcome-sub {
            font-size: 13px;
            opacity: 0.75;
            margin-bottom: 8px;
            text-align: center;
        }
        .welcome-action {
            background: var(--vrutti-accent, #007acc);
            color: #ffffff;
            border: none;
            border-radius: 4px;
            padding: 8px 22px;
            font-size: 13px;
            cursor: pointer;
        }
        .welcome-action:hover {
            filter: brightness(1.1);
        }
        .welcome-hints {
            display: flex;
            gap: 18px;
            font-size: 12px;
            opacity: 0.7;
            margin-top: 10px;
            flex-wrap: wrap;
            justify-content: center;
        }
        .welcome-hints kbd {
            background: var(--vrutti-surface, #1a1b26);
            border: 1px solid var(--vrutti-surface-border, #1f2335);
            border-radius: 3px;
            padding: 1px 6px;
            font-family: inherit;
            margin-right: 4px;
        }
        .empty-pane {
            flex: 1;
            display: flex;
            align-items: center;
            justify-content: center;
            color: var(--vrutti-text);
            font-size: 14px;
            user-select: none;
        }
    `];

    @state()
    public rootNode: LayoutNode = {
        type: 'leaf',
        id: generateId(),
        tabs: [],
        activeTab: null
    };

    @state()
    private activePaneId: PaneId = this.rootNode.id;

    @state()
    private openRunDropdownId: string | null = null;

    @state()
    private customBgType: 'none' | 'image' | 'video' = 'none';

    @state()
    private customBgPath: string = '';

    @state()
    private customBgOpacity: number = 0.15;

    // Resizing state
    private resizingNodeId: string | null = null;
    private resizeStartPos = 0;
    private resizeStartRatio = 0.5;
    private resizeTotalSize = 0;

    private getProcessedBgPath(): string {
        if (!this.customBgPath) return '';
        if (this.customBgPath.match(/^[a-zA-Z]:\\/) || this.customBgPath.match(/^[a-zA-Z]:\//)) {
            let p = this.customBgPath.replace(/\\/g, '/');
            if (!p.startsWith('/')) p = '/' + p;
            return `file://${p}`;
        }
        return this.customBgPath;
    }

    constructor() {
        super();
        this.activePaneId = this.rootNode.id;
    }

    /**
     * ShouldUpdate optimization: Only re-render when layout-relevant properties actually change.
     * Prevents unnecessary re-renders from IPC messages or event handlers that don't affect the layout.
     */
    protected shouldUpdate(changedProperties: Map<string, unknown>): boolean {
        // Only re-render if layout-related properties changed
        const layoutKeys = ['rootNode', 'activePaneId', 'openRunDropdownId', 'customBgType', 'customBgPath', 'customBgOpacity'];
        
        for (const key of layoutKeys) {
            if (changedProperties.has(key)) {
                const oldValue = changedProperties.get(key);
                const newValue = (this as any)[key];
                
                // For objects, check if they're actually different (not just reassigned)
                if (typeof newValue === 'object' && newValue !== null) {
                    if (JSON.stringify(oldValue) !== JSON.stringify(newValue)) {
                        return true;
                    }
                } else if (oldValue !== newValue) {
                    return true;
                }
            }
        }
        
        // If no layout properties changed, skip re-render
        return false;
    }

    connectedCallback() {
        super.connectedCallback();
        window.addEventListener('editor-action', this.handleEditorAction as EventListener);
        window.addEventListener('workspace-loaded', this.handleWorkspaceLoaded as EventListener);
        window.addEventListener('setting-changed', this.handleSettingChanged as EventListener);
        // Attempt initial load if workspace is already set
        if ((window as any).currentWorkspace) {
            this.loadLayoutState((window as any).currentWorkspace);
        }
        this.loadInitialSettings();
    }

    disconnectedCallback() {
        super.disconnectedCallback();
        window.removeEventListener('editor-action', this.handleEditorAction as EventListener);
        window.removeEventListener('workspace-loaded', this.handleWorkspaceLoaded as EventListener);
        window.removeEventListener('setting-changed', this.handleSettingChanged as EventListener);
    }

    private async loadInitialSettings() {
        if ((window as any).vruttiGetSettings) {
            try {
                const settingsStr = await (window as any).vruttiGetSettings();
                const settings = typeof settingsStr === 'string' ? JSON.parse(settingsStr) : settingsStr;
                if (settings) {
                    if (settings['appearance.customBackgroundType']) this.customBgType = settings['appearance.customBackgroundType'];
                    if (settings['appearance.customBackgroundPath']) this.customBgPath = settings['appearance.customBackgroundPath'];
                    if (settings['appearance.customBackgroundOpacity'] !== undefined) this.customBgOpacity = settings['appearance.customBackgroundOpacity'];
                }
            } catch (e) {
                console.warn('Failed to load initial settings for editor layout', e);
            }
        }
    }

    private handleSettingChanged = (e: Event) => {
        const detail = (e as CustomEvent).detail;
        if (detail && detail.key) {
            if (detail.key === 'appearance.customBackgroundType') {
                this.customBgType = detail.value;
            } else if (detail.key === 'appearance.customBackgroundPath') {
                this.customBgPath = detail.value;
            } else if (detail.key === 'appearance.customBackgroundOpacity') {
                this.customBgOpacity = detail.value;
            }
        }
    }

    private handleWorkspaceLoaded = (e: Event) => {
        const detail = (e as CustomEvent).detail;
        if (detail && detail.path) {
            this.loadLayoutState(detail.path);
        }
    }

    private loadLayoutState(workspace: string) {
        try {
            const saved = localStorage.getItem('layoutState_' + workspace);
            if (saved) {
                const state = JSON.parse(saved);
                if (state && state.rootNode) {
                    this.rootNode = state.rootNode;
                    this.activePaneId = state.activePaneId || state.rootNode.id;
                    return;
                }
            }
        } catch (e) {
            console.warn('Failed to load layout state', e);
        }
        // Fallback or new workspace
        this.rootNode = { type: 'leaf', id: generateId(), tabs: [], activeTab: null };
        this.activePaneId = this.rootNode.id;
    }

    private saveLayoutState() {
        const workspace = (window as any).currentWorkspace;
        if (workspace) {
            const state = {
                rootNode: this.rootNode,
                activePaneId: this.activePaneId
            };
            localStorage.setItem('layoutState_' + workspace, JSON.stringify(state));
        }
    }

    updated(changedProperties: Map<string, any>) {
        if (changedProperties.has('rootNode') || changedProperties.has('activePaneId')) {
            this.saveLayoutState();
        }
        
        const hosts = this.renderRoot.querySelectorAll('.editor-host');
        hosts.forEach(host => {
            const key = host.getAttribute('data-cache-key');
            if (key && this.editorCache.has(key)) {
                const el = this.editorCache.get(key)!;
                if (el.parentElement !== host) {
                    host.innerHTML = '';
                    host.appendChild(el);
                }
            }
        });
    }

    private handleEditorAction = (e: Event) => {
        const detail = (e as CustomEvent).detail;
        if (detail.action === 'Start Debugging' || detail.action === 'Run and Debug') {
            const leaf = this.findNode(this.rootNode, this.activePaneId);
            const activeTab = leaf?.type === 'leaf' ? leaf.activeTab : null;
            if (activeTab) this.runFile(activeTab, 'debug');
        } else if (detail.action === 'Run Without Debugging') {
            const leaf = this.findNode(this.rootNode, this.activePaneId);
            const activeTab = leaf?.type === 'leaf' ? leaf.activeTab : null;
            if (activeTab) this.runFile(activeTab, 'run');
        }
    }

    public openFile(filePath: string) {
        // Find active pane or first available leaf
        let targetLeaf = this.findNode(this.rootNode, this.activePaneId) as LeafNode;
        if (!targetLeaf || targetLeaf.type !== 'leaf') {
            targetLeaf = this.findFirstLeaf(this.rootNode)!;
            if (targetLeaf) this.activePaneId = targetLeaf.id;
        }
        
        if (targetLeaf) {
            const newTabs = targetLeaf.tabs.includes(filePath) 
                ? targetLeaf.tabs 
                : [...targetLeaf.tabs, filePath];
                
            this.replaceNode(targetLeaf.id, {
                ...targetLeaf,
                tabs: newTabs,
                activeTab: filePath
            });
            this.dispatchActiveFile(filePath);
            this.requestUpdate();
        }
    }

    public openDiff(modifiedPath: string, originalPath: string) {
        const diffId = `diff|${modifiedPath}|${originalPath}`;
        let targetLeaf = this.findNode(this.rootNode, this.activePaneId) as LeafNode;
        if (!targetLeaf || targetLeaf.type !== 'leaf') {
            targetLeaf = this.findFirstLeaf(this.rootNode)!;
            if (targetLeaf) this.activePaneId = targetLeaf.id;
        }
        
        if (targetLeaf) {
            const newTabs = targetLeaf.tabs.includes(diffId) 
                ? targetLeaf.tabs 
                : [...targetLeaf.tabs, diffId];
                
            this.replaceNode(targetLeaf.id, {
                ...targetLeaf,
                tabs: newTabs,
                activeTab: diffId
            });
            this.dispatchActiveFile(diffId);
            this.requestUpdate();
        }
    }

    public closeActiveEditor() {
        const leaf = this.findNode(this.rootNode, this.activePaneId) as LeafNode;
        if (leaf && leaf.activeTab) {
            const cacheKey = leaf.id + ':' + leaf.activeTab;
            const cachedEl = this.editorCache.get(cacheKey) as any;
            if (cachedEl && cachedEl.dispose) cachedEl.dispose();
            this.editorCache.delete(cacheKey);
            const newTabs = leaf.tabs.filter(t => t !== leaf.activeTab);
            let newActive = newTabs.length > 0 ? newTabs[newTabs.length - 1] : null;
            
            if (newTabs.length === 0 && this.rootNode.id !== leaf.id) {
                this.closePane(leaf.id);
            } else {
                this.replaceNode(leaf.id, {
                    ...leaf,
                    tabs: newTabs,
                    activeTab: newActive
                });
                this.dispatchActiveFile(newActive);
                this.requestUpdate();
            }
        }
    }

    /**
     * Asks the user where the file of the active editor is saved, writes
     * the text of it there, and renames the tab to the new file.
     */
    public async saveActiveEditorAsDialog() {
        const leaf = this.findNode(this.rootNode, this.activePaneId) as LeafNode;
        if (!leaf || !leaf.activeTab) {
            notifyInPage('No file is open');
            return;
        }
        if (!(window as any).vruttiSaveFileDialog) {
            notifyInPage('Save As is not available');
            return;
        }
        const oldPath = leaf.activeTab;
        const suggested = oldPath.split(/[\\/]/).pop() || 'Untitled-1';
        try {
            const jsonStr = await (window as any).vruttiSaveFileDialog(suggested);
            const json = typeof jsonStr === 'string' ? JSON.parse(jsonStr) : jsonStr;
            if (!json || !json.path) return; // the dialog was closed

            const newPath = String(json.path);
            const cachedEl = this.editorCache.get(leaf.id + ':' + oldPath) as any;
            if (!cachedEl || !cachedEl.saveAs) {
                notifyInPage('Save As is not available');
                return;
            }
            const ok = await cachedEl.saveAs(newPath);
            if (!ok) return;

            // The tab of the file takes the name of the new file, and the
            // editor of it moves to the cache key of the new name.
            const tabs = leaf.tabs.map(t => (t === oldPath ? newPath : t));
            this.replaceNode(leaf.id, { ...leaf, tabs, activeTab: newPath });
            this.editorCache.delete(leaf.id + ':' + oldPath);
            this.editorCache.set(leaf.id + ':' + newPath, cachedEl);
            this.dispatchActiveFile(newPath);
            this.requestUpdate();
        } catch (err) {
            console.error('Save As failed:', err);
            notifyInPage('The file could not be saved');
        }
    }

    private async runFile(filePath: string | null, mode: 'run' | 'params' | 'debug' = 'run') {
        if (!filePath) return;
        this.openRunDropdownId = null;
        
        if (mode === 'debug') {
            window.dispatchEvent(new CustomEvent('menu-action', { detail: { action: 'New Terminal' }, bubbles: true, composed: true }));
            window.dispatchEvent(new CustomEvent('switch-to-debug-panel'));
            window.dispatchEvent(new CustomEvent('switch-to-debug-console'));
            setTimeout(() => {
                const app = document.querySelector('vrutti-app');
                const sidebar = app?.shadowRoot?.querySelector('vrutti-sidebar');
                const debugSidebar = sidebar?.shadowRoot?.querySelector('vrutti-debug-sidebar') as any;
                if (debugSidebar && debugSidebar.sendDapCommand) {
                    debugSidebar.sendDapCommand('start');
                } else if ((window as any).sendIpcMessage) {
                    (window as any).sendIpcMessage('dap/start', JSON.stringify({ type: 'node', cwd: '' }));
                }
            }, 150);
            return;
        }

        let params = "";
        if (mode === 'params') {
            const userInput = window.prompt("Enter command line parameters for this execution:");
            if (userInput === null) return;
            params = userInput;
        }

        if ((window as any).sendIpcMessage) {
            try {
                // Trigger terminal to open
                window.dispatchEvent(new CustomEvent('menu-action', { detail: { action: 'New Terminal' }, bubbles: true, composed: true }));
                
                // Wait for the DOM to mount the terminal before sending the IPC
                await new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)));

                (window as any).sendIpcMessage("editor/run", JSON.stringify({
                    file: filePath,
                    mode: mode,
                    params: params
                }));
            } catch (e) {
                console.error("Failed to trigger run via IPC", e);
            }
        } else {
            console.warn("Backend run functionality not connected yet.");
            notifyInPage("The running of a file is not built yet");
        }
    }

    private dispatchActiveFile(path: string | null) {
        (window as any).currentActiveFile = path;
        window.dispatchEvent(new CustomEvent('active-file-changed', {
            detail: { path }
        }));
    }

    private findNode(node: LayoutNode, id: string): LayoutNode | null {
        if (node.id === id) return node;
        if (node.type === 'split') {
            return this.findNode(node.first, id) || this.findNode(node.second, id);
        }
        return null;
    }

    private findFirstLeaf(node: LayoutNode): LeafNode | null {
        if (node.type === 'leaf') return node;
        return this.findFirstLeaf(node.first) || this.findFirstLeaf(node.second);
    }

    private getParent(node: LayoutNode, id: string): SplitNode | null {
        if (node.type === 'leaf') return null;
        if (node.first.id === id || node.second.id === id) return node;
        return this.getParent(node.first, id) || this.getParent(node.second, id);
    }

    private replaceNode(id: string, newNode: LayoutNode) {
        if (this.rootNode.id === id) {
            this.rootNode = newNode;
        } else {
            const parent = this.getParent(this.rootNode, id);
            if (parent) {
                if (parent.first.id === id) parent.first = newNode;
                else parent.second = newNode;
            }
        }
    }

    private splitPane(leafId: string, direction: 'horizontal' | 'vertical') {
        const leaf = this.findNode(this.rootNode, leafId) as LeafNode;
        if (!leaf) return;

        const newLeaf: LeafNode = {
            type: 'leaf',
            id: generateId(),
            tabs: [],
            activeTab: null
        };

        const split: SplitNode = {
            type: 'split',
            id: generateId(),
            direction,
            ratio: 0.5,
            first: leaf,
            second: newLeaf
        };

        this.replaceNode(leafId, split);
        this.activePaneId = newLeaf.id;
        this.requestUpdate();
    }

    private closePane(leafId: string) {
        const leaf = this.findNode(this.rootNode, leafId) as LeafNode;
        if (leaf && leaf.tabs) {
            leaf.tabs.forEach(tab => {
                const cacheKey = leafId + ':' + tab;
                const cachedEl = this.editorCache.get(cacheKey) as any;
                if (cachedEl && cachedEl.dispose) cachedEl.dispose();
                this.editorCache.delete(cacheKey);
            });
        }

        if (this.rootNode.id === leafId) {
            // Cannot close root, just empty it
            (this.rootNode as LeafNode).tabs = [];
            (this.rootNode as LeafNode).activeTab = null;
            this.requestUpdate();
            return;
        }

        const parent = this.getParent(this.rootNode, leafId);
        if (parent) {
            const sibling = parent.first.id === leafId ? parent.second : parent.first;
            this.replaceNode(parent.id, sibling);
            
            // if active pane was deleted, activate first available leaf
            if (this.activePaneId === leafId) {
                const firstLeaf = this.findFirstLeaf(this.rootNode);
                if (firstLeaf) {
                    this.activePaneId = firstLeaf.id;
                    this.dispatchActiveFile(firstLeaf.activeTab);
                }
            }
            this.requestUpdate();
        }
    }

    private closeTab(leafId: string, filePath: string, e: Event) {
        e.stopPropagation();
        const leaf = this.findNode(this.rootNode, leafId) as LeafNode;
        if (!leaf) return;

        const cacheKey = leafId + ':' + filePath;
        const cachedEl = this.editorCache.get(cacheKey) as any;
        if (cachedEl && cachedEl.dispose) cachedEl.dispose();
        this.editorCache.delete(cacheKey);

        const newTabs = leaf.tabs.filter(t => t !== filePath);
        let newActive = leaf.activeTab;
        if (leaf.activeTab === filePath) {
            newActive = newTabs.length > 0 ? newTabs[newTabs.length - 1] : null;
        }
        
        // Auto-close pane if empty and not root
        if (newTabs.length === 0 && this.rootNode.id !== leafId) {
            this.closePane(leafId);
        } else {
            this.replaceNode(leafId, {
                ...leaf,
                tabs: newTabs,
                activeTab: newActive
            });
            if (this.activePaneId === leafId) {
                this.dispatchActiveFile(newActive);
            }
            this.requestUpdate();
        }
    }

    private activateTab(leafId: string, filePath: string) {
        const leaf = this.findNode(this.rootNode, leafId) as LeafNode;
        if (leaf) {
            this.replaceNode(leafId, {
                ...leaf,
                activeTab: filePath
            });
            this.activePaneId = leafId;
            this.dispatchActiveFile(filePath);
            this.requestUpdate();
        }
    }

    // --- Resizing logic ---

    private startResize = (e: MouseEvent, splitId: string, direction: 'horizontal' | 'vertical') => {
        this.resizingNodeId = splitId;
        const split = this.findNode(this.rootNode, splitId) as SplitNode;
        if (!split) return;

        this.resizeStartRatio = split.ratio;
        
        // Need parent container size
        const target = e.target as HTMLElement;
        const parent = target.parentElement as HTMLElement;
        this.resizeTotalSize = direction === 'horizontal' ? parent.clientWidth : parent.clientHeight;
        
        this.resizeStartPos = direction === 'horizontal' ? e.clientX : e.clientY;

        window.addEventListener('mousemove', this.doResize);
        window.addEventListener('mouseup', this.stopResize);
        document.body.style.cursor = direction === 'horizontal' ? 'col-resize' : 'row-resize';
    };

    private doResize = (e: MouseEvent) => {
        if (!this.resizingNodeId) return;
        const split = this.findNode(this.rootNode, this.resizingNodeId) as SplitNode;
        if (!split) return;

        const currentPos = split.direction === 'horizontal' ? e.clientX : e.clientY;
        const delta = currentPos - this.resizeStartPos;
        const deltaRatio = delta / this.resizeTotalSize;
        
        let newRatio = this.resizeStartRatio + deltaRatio;
        if (newRatio < 0.1) newRatio = 0.1;
        if (newRatio > 0.9) newRatio = 0.9;
        
        split.ratio = newRatio;
        this.requestUpdate();
    };

    private stopResize = () => {
        this.resizingNodeId = null;
        window.removeEventListener('mousemove', this.doResize);
        window.removeEventListener('mouseup', this.stopResize);
        document.body.style.cursor = '';
    };

    // --- Rendering ---

    private getBasename(path: string) {
        if (path.startsWith('diff|')) {
            const parts = path.split('|');
            const modName = parts[1].split(/[\\/]/).pop() || parts[1];
            return `Diff: ${modName}`;
        }
        return path.split(/[\\/]/).pop() || path;
    }
    
    private onDragStart(e: DragEvent, sourceLeafId: string, filePath: string) {
        if (e.dataTransfer) {
            e.dataTransfer.setData('application/json', JSON.stringify({ sourceLeafId, filePath }));
            e.dataTransfer.effectAllowed = 'move';
        }
    }

    private onDrop(e: DragEvent, targetLeafId: string) {
        e.preventDefault();
        if (e.dataTransfer) {
            // Handle OS drag and drop
            if (e.dataTransfer.files && e.dataTransfer.files.length > 0) {
                for (let i = 0; i < e.dataTransfer.files.length; i++) {
                    const file = e.dataTransfer.files[i];
                    // file.path is available in many webviews like electron
                    const path = (file as any).path || file.name;
                    this.activePaneId = targetLeafId;
                    this.openFile(path);
                }
                return;
            }

            const dataStr = e.dataTransfer.getData('application/json');
            if (dataStr) {
                try {
                    const data = JSON.parse(dataStr);
                    if (data.sourceLeafId && data.filePath) {
                        this.moveTab(data.sourceLeafId, targetLeafId, data.filePath);
                    } else if (data.source === 'explorer' && data.filePath) {
                        this.activePaneId = targetLeafId;
                        this.openFile(data.filePath);
                    }
                } catch (e) {
                    console.error('[EditorLayout] Failed to parse drop data:', e);
                }
            }
        }
    }

    private moveTab(sourceLeafId: string, targetLeafId: string, filePath: string) {
        if (sourceLeafId === targetLeafId) return;

        const sourceLeaf = this.findNode(this.rootNode, sourceLeafId) as LeafNode;
        const targetLeaf = this.findNode(this.rootNode, targetLeafId) as LeafNode;
        if (!sourceLeaf || !targetLeaf) return;

        const sourceCacheKey = sourceLeafId + ':' + filePath;
        const targetCacheKey = targetLeafId + ':' + filePath;
        if (this.editorCache.has(sourceCacheKey)) {
            this.editorCache.set(targetCacheKey, this.editorCache.get(sourceCacheKey)!);
            this.editorCache.delete(sourceCacheKey);
        }

        const newSourceTabs = sourceLeaf.tabs.filter(t => t !== filePath);
        let newSourceActive = sourceLeaf.activeTab;
        if (sourceLeaf.activeTab === filePath) {
            newSourceActive = newSourceTabs.length > 0 ? newSourceTabs[newSourceTabs.length - 1] : null;
        }

        const newTargetTabs = targetLeaf.tabs.includes(filePath) ? targetLeaf.tabs : [...targetLeaf.tabs, filePath];
        
        this.replaceNode(sourceLeafId, {
            ...sourceLeaf,
            tabs: newSourceTabs,
            activeTab: newSourceActive
        });

        this.replaceNode(targetLeafId, {
            ...targetLeaf,
            tabs: newTargetTabs,
            activeTab: filePath
        });

        this.activePaneId = targetLeafId;
        this.dispatchActiveFile(filePath);

        if (newSourceTabs.length === 0 && this.rootNode.id !== sourceLeafId) {
            this.closePane(sourceLeafId);
        } else {
            this.requestUpdate();
        }
    }

    private editorCache = new Map<string, HTMLElement>();

    private renderEditorComponent(filePath: string, leafId: string) {
        const cacheKey = leafId + ':' + filePath;
        if (!this.editorCache.has(cacheKey)) {
            if (filePath.startsWith('diff|')) {
                const parts = filePath.split('|');
                const modifiedPath = parts[1];
                const originalPath = parts[2] || '';
                
                const el = document.createElement('vrutti-diff-editor') as any;
                el.modifiedPath = modifiedPath;
                el.originalPath = originalPath;
                el.style.flex = '1 1 0%';
                el.style.width = '100%';
                el.style.height = '100%';
                this.editorCache.set(cacheKey, el);
            } else {
                const extMatch = filePath.match(/\.([^.]+)$/);
                const ext = extMatch ? extMatch[1].toLowerCase() : '';
                const provider = registry.getEditorProviderForExtension(ext) || registry.getEditorProviderForExtension('*');
                const componentName = provider?.component || 'vrutti-editor';
                
                const el = document.createElement(componentName) as any;
                el.filePath = filePath;
                el.style.flex = '1 1 0%';
                el.style.width = '100%';
                el.style.height = '100%';
                this.editorCache.set(cacheKey, el);
            }
        }
        return html`<div class="editor-host" data-cache-key="${cacheKey}" style="flex: 1; min-width: 0; min-height: 0; display: flex;"></div>`;
    }

    private renderBreadcrumbs(filePath: string) {
        if (filePath.startsWith('diff|')) {
            const parts = filePath.split('|');
            return html`<span style="opacity:0.8;">Working Tree</span> <span style="margin: 0 4px; opacity:0.5;">&gt;</span> <span>${parts[1].split(/[\\/]/).pop()}</span>`;
        }
        let p = filePath.replace(/\\/g, '/');
        const workspace = (window as any).currentWorkspace;
        if (workspace) {
            const w = workspace.replace(/\\/g, '/');
            if (p.toLowerCase().startsWith(w.toLowerCase())) {
                p = p.substring(w.length);
                if (p.startsWith('/')) p = p.substring(1);
            }
        }
        const segments = p.split('/');
        return html`
            ${segments.map((seg, i) => html`
                <span style="${i === segments.length - 1 ? 'font-weight: 500; color: var(--vrutti-text-bright);' : 'opacity: 0.8;'}">${seg}</span>
                ${i < segments.length - 1 ? html`<span style="margin: 0 4px; opacity: 0.5;">&gt;</span>` : ''}
            `)}
        `;
    }

    private renderLeaf(leaf: LeafNode): TemplateResult {
        return html`
            <div class="leaf-container" @click=${() => { this.activePaneId = leaf.id; this.requestUpdate(); }}>
                <div style="display: flex; background: var(--vrutti-surface); height: 35px; min-height: 35px; border-bottom: 1px solid var(--vrutti-surface-border);">
                    <div class="tabs-header" style="flex: 1; border-bottom: none; height: 100%; min-height: 100%;" @dragover=${(e: DragEvent) => e.preventDefault()} @drop=${(e: DragEvent) => this.onDrop(e, leaf.id)}>
                        ${leaf.tabs.map(tab => html`
                        <div class="tab ${leaf.activeTab === tab ? 'active' : ''}" 
                             draggable="true" 
                             @dragstart=${(e: DragEvent) => this.onDragStart(e, leaf.id, tab)}
                             @click=${() => this.activateTab(leaf.id, tab)}>
                            <span class="tab-title" title="${tab}">${this.getBasename(tab)}</span>
                            <span class="tab-close" @click=${(e: Event) => this.closeTab(leaf.id, tab, e)}>
                                <svg viewBox="0 0 16 16" width="12" height="12" fill="currentColor"><path d="M4.28 3.22a.75.75 0 0 0-1.06 1.06L6.94 8l-3.72 3.72a.75.75 0 1 0 1.06 1.06L8 9.06l3.72 3.72a.75.75 0 1 0 1.06-1.06L9.06 8l3.72-3.72a.75.75 0 0 0-1.06-1.06L8 6.94 4.28 3.22z"/></svg>
                            </span>
                        </div>
                    `)}
                    </div>
                    <div class="pane-actions" style="margin-left: auto; background: var(--vrutti-surface); z-index: 100;">
                        ${leaf.activeTab ? html`
                            <div style="position: relative; display: flex;">
                                <button class="pane-action" title="Run File" @click=${() => this.runFile(leaf.activeTab, 'run')}>
                                    <svg viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M4 2v12l10-6L4 2z"/></svg>
                                </button>
                                <button class="pane-action" style="margin-left: 0; padding-left: 2px; padding-right: 2px;" @click=${() => this.openRunDropdownId = this.openRunDropdownId === leaf.id ? null : leaf.id}>
                                    <svg viewBox="0 0 16 16" width="10" height="10" fill="currentColor"><path d="M4 6h8l-4 5z"/></svg>
                                </button>
                                ${this.openRunDropdownId === leaf.id ? html`
                                    <div style="position: absolute; top: 100%; right: 0; background: var(--vrutti-surface); border: 1px solid var(--vrutti-surface-border); border-radius: 4px; z-index: 1000; min-width: 150px; box-shadow: 0 4px 6px rgba(0,0,0,0.3);">
                                        <div style="padding: 6px 12px; cursor: pointer; font-size: 12px; color: var(--vrutti-text);" @click=${() => this.runFile(leaf.activeTab, 'run')} onmouseover="this.style.background='var(--vrutti-surface-border)'" onmouseout="this.style.background='transparent'">Run File</div>
                                        <div style="padding: 6px 12px; cursor: pointer; font-size: 12px; color: var(--vrutti-text);" @click=${() => this.runFile(leaf.activeTab, 'params')} onmouseover="this.style.background='var(--vrutti-surface-border)'" onmouseout="this.style.background='transparent'">Run with params</div>
                                        <div style="padding: 6px 12px; cursor: pointer; font-size: 12px; color: var(--vrutti-text);" @click=${() => this.runFile(leaf.activeTab, 'debug')} onmouseover="this.style.background='var(--vrutti-surface-border)'" onmouseout="this.style.background='transparent'">Run and Debug</div>
                                    </div>
                                ` : ''}
                            </div>
                        ` : ''}
                        <button class="pane-action" title="Split Right" @click=${() => this.splitPane(leaf.id, 'horizontal')}>
                            <svg viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M2 2h12v12H2V2zm5 11h6V3H7v10zM3 13h3V3H3v10z"/></svg>
                        </button>
                        <button class="pane-action" title="Split Down" @click=${() => this.splitPane(leaf.id, 'vertical')}>
                            <svg viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M2 2h12v12H2V2zm11 5V3H3v4h10zM13 8H3v5h10V8z"/></svg>
                        </button>
                        ${this.rootNode.id !== leaf.id ? html`
                            <button class="pane-action" title="Close Pane" @click=${() => this.closePane(leaf.id)}>
                                <svg viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M4.28 3.22a.75.75 0 0 0-1.06 1.06L6.94 8l-3.72 3.72a.75.75 0 1 0 1.06 1.06L8 9.06l3.72 3.72a.75.75 0 1 0 1.06-1.06L9.06 8l3.72-3.72a.75.75 0 0 0-1.06-1.06L8 6.94 4.28 3.22z"/></svg>
                            </button>
                        ` : ''}
                    </div>
                </div>
                ${leaf.activeTab ? html`
                    <div class="breadcrumb-bar" style="display: flex; align-items: center; padding: 4px 12px; font-size: 13px; background: var(--vrutti-bg); color: var(--vrutti-text); opacity: 0.8; border-bottom: 1px solid var(--vrutti-surface-border); min-height: 22px;">
                        ${this.renderBreadcrumbs(leaf.activeTab)}
                    </div>
                ` : ''}
                <div class="editor-area ${this.activePaneId === leaf.id ? 'active-pane' : ''}" style="${this.activePaneId === leaf.id ? 'box-shadow: inset 0 0 0 1px var(--vrutti-surface-border);' : ''}">
                    ${leaf.activeTab ? this.renderEditorComponent(leaf.activeTab, leaf.id) : html`
                        <div class="empty-pane" style="position: relative; width: 100%; height: 100%; overflow: hidden;">
                            ${this.customBgType === 'video' && this.customBgPath ? html`
                                <video src="${this.getProcessedBgPath()}" autoplay loop muted style="position: absolute; top: 50%; left: 50%; transform: translate(-50%, -50%); min-width: 100%; min-height: 100%; width: auto; height: auto; opacity: ${this.customBgOpacity}; pointer-events: none; user-select: none; object-fit: cover;"></video>
                            ` : this.customBgType === 'image' && this.customBgPath ? html`
                                <img src="${this.getProcessedBgPath()}" style="position: absolute; top: 50%; left: 50%; transform: translate(-50%, -50%); min-width: 100%; min-height: 100%; width: auto; height: auto; opacity: ${this.customBgOpacity}; pointer-events: none; user-select: none; object-fit: cover;" />
                            ` : html`
                                <div class="welcome">
                                    <img class="welcome-logo" src="./vrutti-logo.png" alt="" />
                                    <div class="welcome-title">Vrutti Code Editor</div>
                                    <button class="welcome-action" @click=${() => registry.executeCommand('vrutti.action.openFolder')}>Open Folder</button>
                                    <div class="welcome-hints">
                                        <span><kbd>Ctrl+Shift+P</kbd> commands</span>
                                        <span><kbd>Ctrl+P</kbd> go to file</span>
                                        <span><kbd>Ctrl+Shift+O</kbd> open folder</span>
                                    </div>
                                </div>
                            `}
                        </div>
                    `}
                </div>
            </div>
        `;
    }

    private renderNode(node: LayoutNode): TemplateResult {
        if (node.type === 'leaf') {
            return this.renderLeaf(node);
        } else {
            return html`
                <div class="split-container ${node.direction}">
                    <div class="split-pane" style="flex: ${node.ratio} 1 0%;">
                        ${this.renderNode(node.first)}
                    </div>
                    <div class="sash ${this.resizingNodeId === node.id ? 'active' : ''}" @mousedown=${(e: MouseEvent) => this.startResize(e, node.id, node.direction)}></div>
                    <div class="split-pane" style="flex: ${1 - node.ratio} 1 0%;">
                        ${this.renderNode(node.second)}
                    </div>
                </div>
            `;
        }
    }

    render() {
        return this.renderNode(this.rootNode);
    }
}
