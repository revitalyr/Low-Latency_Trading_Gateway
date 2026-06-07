class MermaidHeightAdjuster {
    constructor() {
        this.renderedTabs = new Set();
        this.scale = 1.0;
        this.currentTab = null;
        this.activeDiagram = null;
    }

    setupTabSwitching() {
        document.querySelectorAll('.nav-tab').forEach(tab => {
            tab.addEventListener('click', () => {
                const tabName = tab.dataset.tab;
                this.switchTab(tabName);
            });
        });
    }

    switchTab(tabName) {
        document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
        document.querySelectorAll('.tab-content').forEach(t => t.classList.remove('active'));

        const tabEl = document.querySelector(`.nav-tab[data-tab="${tabName}"]`);
        const contentEl = document.getElementById(tabName);
        if (tabEl) tabEl.classList.add('active');
        if (contentEl) contentEl.classList.add('active');

        this.currentTab = tabName;
        this.resetScale();
        this.renderAndScale(tabName);
    }

    async renderAndScale(tabName) {
        if (this.renderedTabs.has(tabName)) {
            this.activeDiagram = document.querySelector(`#${tabName} .diagram-container`);
            if (this.activeDiagram) {
                this.adjustDiagram(this.activeDiagram);
            }
            return;
        }

        if (typeof mermaid === 'undefined') {
            console.error('Mermaid not loaded');
            return;
        }

        const diagramEl = document.querySelector(`#${tabName} .mermaid`);
        if (!diagramEl) return;

        // Save original definition before showing placeholder
        const originalDef = diagramEl.dataset.originalDefinition || diagramEl.textContent.trim();
        if (!diagramEl.dataset.originalDefinition) {
            diagramEl.dataset.originalDefinition = originalDef;
        }

        // Show placeholder while rendering
        diagramEl.textContent = '⏳ Rendering diagram...';

        await new Promise(resolve => setTimeout(resolve, 100));

        // Restore original definition and render
        diagramEl.textContent = originalDef;

        try {
            await mermaid.run({ nodes: [diagramEl] });
        } catch (e) {
            console.warn('Mermaid render failed:', e);
            diagramEl.innerHTML = '<div style="color:#dc3545;padding:20px;">Diagram render error</div>';
            return;
        }

        this.renderedTabs.add(tabName);

        const container = document.querySelector(`#${tabName} .diagram-container`);
        if (container) {
            this.activeDiagram = container;
            this.adjustDiagram(container);
        }
    }

    setupScaleControls() {
        document.addEventListener('click', (e) => {
            const target = e.target.closest('[data-scale-delta]');
            if (target) {
                const delta = parseFloat(target.dataset.scaleDelta);
                this.changeScale(delta);
                return;
            }
            const reset = e.target.closest('[data-reset-scale]');
            if (reset) {
                this.resetScale();
            }
        });
    }

    changeScale(delta) {
        const newScale = this.scale + delta;
        if (newScale >= 0.5 && newScale <= 2.0) {
            this.scale = newScale;
            this.updateScaleDisplay();
            if (this.activeDiagram) {
                this.applyScale();
            }
        }
    }

    resetScale() {
        this.scale = 1.0;
        this.updateScaleDisplay();
        if (this.activeDiagram) {
            this.applyScale();
        }
    }

    applyScale() {
        const svg = this.activeDiagram.querySelector('svg');
        if (svg) {
            const w = parseFloat(svg.getAttribute('width') || svg.viewBox?.baseVal?.width || 800);
            const h = parseFloat(svg.getAttribute('height') || svg.viewBox?.baseVal?.height || 600);
            svg.style.width = (w * this.scale) + 'px';
            svg.style.height = (h * this.scale) + 'px';
        }
        this.adjustDiagram(this.activeDiagram);
    }

    updateScaleDisplay() {
        document.querySelectorAll('.scale-display').forEach(el => {
            el.textContent = Math.round(this.scale * 100) + '%';
        });
    }

    adjustDiagram(container) {
        if (!container) return;
        const svg = container.querySelector('svg');
        if (svg) {
            let w = parseFloat(svg.getAttribute('width') || svg.viewBox?.baseVal?.width || 800);
            let h = parseFloat(svg.getAttribute('height') || svg.viewBox?.baseVal?.height || 600);
            if (svg.viewBox && svg.viewBox.baseVal) {
                w = svg.viewBox.baseVal.width;
                h = svg.viewBox.baseVal.height;
            }
            const sw = w * this.scale + 40;
            const sh = h * this.scale + 40;
            container.style.minWidth = Math.max(sw, 400) + 'px';
            container.style.minHeight = Math.max(sh, 300) + 'px';
        } else {
            container.style.minWidth = '400px';
            container.style.minHeight = '300px';
        }
    }
}
