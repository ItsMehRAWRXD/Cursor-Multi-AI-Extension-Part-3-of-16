/**
 * Amazon Q Co-Pilot Service
 * AI-Powered Code Completion and Suggestions
 */

class AmazonQCopilot {
    constructor(ide) {
        this.ide = ide;
        this.isInitialized = false;
        this.suggestions = [];
        this.currentSuggestion = null;
        this.isProcessing = false;
        
        // Configuration
        this.config = {
            enabled: true,
            autoComplete: true,
            inlineSuggestions: true,
            suggestionDelay: 300,
            maxSuggestions: 5,
            contextLines: 10
        };
        
        // State
        this.lastCursorPosition = null;
        this.lastContent = '';
        this.suggestionTimeout = null;
        
        this.initialize();
    }

    async initialize() {
        try {
            console.log('Initializing Amazon Q Co-Pilot...');
            
            // Load configuration from preferences
            this.loadConfiguration();
            
            // Set up event listeners
            this.setupEventListeners();
            
            this.isInitialized = true;
            console.log('Amazon Q Co-Pilot initialized successfully!');
            
        } catch (error) {
            console.error('Failed to initialize Amazon Q Co-Pilot:', error);
        }
    }

    loadConfiguration() {
        const preferences = this.ide.preferences || {};
        this.config = { ...this.config, ...preferences.copilot };
    }

    setupEventListeners() {
        // Listen for editor changes
        if (this.ide.editor) {
            this.ide.editor.on('change', (cm, change) => {
                this.onTextChange(cm, change);
            });
            
            this.ide.editor.on('cursorActivity', (cm) => {
                this.onCursorMove(cm);
            });
            
            this.ide.editor.on('focus', () => {
                this.onEditorFocus();
            });
            
            this.ide.editor.on('blur', () => {
                this.onEditorBlur();
            });
        }
    }

    onTextChange(cm, change) {
        if (!this.config.enabled || this.isProcessing) return;
        
        // Clear previous timeout
        if (this.suggestionTimeout) {
            clearTimeout(this.suggestionTimeout);
        }
        
        // Debounce suggestions
        this.suggestionTimeout = setTimeout(() => {
            this.generateSuggestions(cm);
        }, this.config.suggestionDelay);
    }

    onCursorMove(cm) {
        if (!this.config.enabled) return;
        
        const cursor = cm.getCursor();
        const content = cm.getValue();
        
        // Check if we should show suggestions
        if (this.shouldShowSuggestions(cursor, content)) {
            this.generateSuggestions(cm);
        }
    }

    onEditorFocus() {
        // Refresh suggestions when editor gains focus
        if (this.config.enabled && this.ide.editor) {
            this.generateSuggestions(this.ide.editor);
        }
    }

    onEditorBlur() {
        // Clear suggestions when editor loses focus
        this.clearSuggestions();
    }

    shouldShowSuggestions(cursor, content) {
        const line = content.split('\n')[cursor.line];
        
        // Don't suggest in comments
        if (line.trim().startsWith('//') || line.trim().startsWith('/*')) {
            return false;
        }
        
        // Don't suggest in strings
        const beforeCursor = line.substring(0, cursor.ch);
        const singleQuotes = (beforeCursor.match(/'/g) || []).length;
        const doubleQuotes = (beforeCursor.match(/"/g) || []).length;
        
        if (singleQuotes % 2 === 1 || doubleQuotes % 2 === 1) {
            return false;
        }
        
        // Suggest after certain triggers
        const triggers = ['.', '(', '[', '{', '=', ' ', '\n', ';'];
        const lastChar = beforeCursor.slice(-1);
        
        return triggers.includes(lastChar);
    }

    async generateSuggestions(cm) {
        if (!this.config.enabled || this.isProcessing) return;
        
        this.isProcessing = true;
        
        try {
            const cursor = cm.getCursor();
            const content = cm.getValue();
            const context = this.getContext(cm, cursor);
            
            // Generate suggestions based on context
            const suggestions = await this.getSuggestions(context);
            
            if (suggestions.length > 0) {
                this.showSuggestions(suggestions, cm, cursor);
            }
            
        } catch (error) {
            console.error('Error generating suggestions:', error);
        } finally {
            this.isProcessing = false;
        }
    }

    getContext(cm, cursor) {
        const content = cm.getValue();
        const lines = content.split('\n');
        const currentLine = lines[cursor.line];
        
        // Get surrounding context
        const startLine = Math.max(0, cursor.line - this.config.contextLines);
        const endLine = Math.min(lines.length - 1, cursor.line + this.config.contextLines);
        const contextLines = lines.slice(startLine, endLine + 1);
        
        // Get current word/token
        const beforeCursor = currentLine.substring(0, cursor.ch);
        const afterCursor = currentLine.substring(cursor.ch);
        
        // Determine language
        const mode = cm.getMode();
        const language = this.getLanguageFromMode(mode);
        
        return {
            language,
            content: contextLines.join('\n'),
            currentLine,
            beforeCursor,
            afterCursor,
            cursor,
            lines: contextLines,
            lineNumber: cursor.line
        };
    }

    getLanguageFromMode(mode) {
        const modeMap = {
            'javascript': 'javascript',
            'python': 'python',
            'xml': 'html',
            'css': 'css',
            'sql': 'sql',
            'shell': 'bash'
        };
        
        return modeMap[mode.name] || 'javascript';
    }

    async getSuggestions(context) {
        // In a real implementation, this would call the Amazon Q API
        // For now, we'll generate contextual suggestions
        
        const suggestions = [];
        
        // Generate suggestions based on context
        suggestions.push(...this.generateVariableSuggestions(context));
        suggestions.push(...this.generateFunctionSuggestions(context));
        suggestions.push(...this.generateMethodSuggestions(context));
        suggestions.push(...this.generateImportSuggestions(context));
        suggestions.push(...this.generateTemplateSuggestions(context));
        
        // Sort by relevance and limit
        return suggestions
            .sort((a, b) => b.relevance - a.relevance)
            .slice(0, this.config.maxSuggestions);
    }

    generateVariableSuggestions(context) {
        const suggestions = [];
        const { beforeCursor, language } = context;
        
        // Extract variable names from context
        const variableRegex = /(?:var|let|const|function)\s+([a-zA-Z_$][a-zA-Z0-9_$]*)/g;
        const matches = context.content.match(variableRegex);
        
        if (matches) {
            matches.forEach(match => {
                const variableName = match.split(/\s+/).pop();
                suggestions.push({
                    text: variableName,
                    type: 'variable',
                    relevance: 0.8,
                    description: `Variable: ${variableName}`
                });
            });
        }
        
        // Common variable patterns
        const commonVars = ['data', 'result', 'response', 'error', 'config', 'options'];
        commonVars.forEach(varName => {
            suggestions.push({
                text: varName,
                type: 'variable',
                relevance: 0.6,
                description: `Common variable: ${varName}`
            });
        });
        
        return suggestions;
    }

    generateFunctionSuggestions(context) {
        const suggestions = [];
        const { beforeCursor, language } = context;
        
        // Language-specific functions
        const functionMap = {
            javascript: [
                'console.log', 'console.error', 'console.warn',
                'setTimeout', 'setInterval', 'clearTimeout', 'clearInterval',
                'JSON.stringify', 'JSON.parse', 'Array.isArray',
                'Object.keys', 'Object.values', 'Object.entries'
            ],
            python: [
                'print', 'len', 'str', 'int', 'float', 'list', 'dict',
                'range', 'enumerate', 'zip', 'map', 'filter', 'reduce'
            ],
            html: [
                'document.getElementById', 'document.querySelector',
                'document.createElement', 'element.appendChild',
                'element.removeChild', 'element.setAttribute'
            ]
        };
        
        const functions = functionMap[language] || functionMap.javascript;
        
        functions.forEach(func => {
            suggestions.push({
                text: func,
                type: 'function',
                relevance: 0.7,
                description: `${language} function: ${func}`
            });
        });
        
        return suggestions;
    }

    generateMethodSuggestions(context) {
        const suggestions = [];
        const { beforeCursor } = context;
        
        // Check if we're after a dot
        if (beforeCursor.endsWith('.')) {
            const objectSuggestions = [
                'length', 'push', 'pop', 'shift', 'unshift', 'slice', 'splice',
                'indexOf', 'includes', 'find', 'filter', 'map', 'reduce',
                'toString', 'toLowerCase', 'toUpperCase', 'trim', 'split',
                'replace', 'match', 'test', 'exec'
            ];
            
            objectSuggestions.forEach(method => {
                suggestions.push({
                    text: method,
                    type: 'method',
                    relevance: 0.9,
                    description: `Method: ${method}`
                });
            });
        }
        
        return suggestions;
    }

    generateImportSuggestions(context) {
        const suggestions = [];
        const { language } = context;
        
        // Check if we're in an import statement
        if (context.currentLine.trim().startsWith('import') || 
            context.currentLine.trim().startsWith('from')) {
            
            const importMap = {
                javascript: [
                    'react', 'lodash', 'axios', 'moment', 'uuid',
                    'express', 'fs', 'path', 'crypto', 'util'
                ],
                python: [
                    'os', 'sys', 'json', 'datetime', 'random',
                    'requests', 'pandas', 'numpy', 'flask', 'django'
                ]
            };
            
            const imports = importMap[language] || [];
            imports.forEach(module => {
                suggestions.push({
                    text: module,
                    type: 'import',
                    relevance: 0.8,
                    description: `Import module: ${module}`
                });
            });
        }
        
        return suggestions;
    }

    generateTemplateSuggestions(context) {
        const suggestions = [];
        const { language, beforeCursor } = context;
        
        // Code templates
        const templates = this.getCodeTemplates(language);
        
        templates.forEach(template => {
            if (this.matchesTemplate(beforeCursor, template.trigger)) {
                suggestions.push({
                    text: template.code,
                    type: 'template',
                    relevance: 0.9,
                    description: template.description,
                    isTemplate: true
                });
            }
        });
        
        return suggestions;
    }

    getCodeTemplates(language) {
        const templates = {
            javascript: [
                {
                    trigger: 'function',
                    code: 'function functionName() {\n    // Function body\n}',
                    description: 'Function declaration'
                },
                {
                    trigger: 'async',
                    code: 'async function functionName() {\n    // Async function body\n}',
                    description: 'Async function declaration'
                },
                {
                    trigger: 'try',
                    code: 'try {\n    // Code that might throw\n} catch (error) {\n    // Error handling\n}',
                    description: 'Try-catch block'
                },
                {
                    trigger: 'if',
                    code: 'if (condition) {\n    // Code block\n}',
                    description: 'If statement'
                },
                {
                    trigger: 'for',
                    code: 'for (let i = 0; i < array.length; i++) {\n    // Loop body\n}',
                    description: 'For loop'
                },
                {
                    trigger: 'foreach',
                    code: 'array.forEach((item, index) => {\n    // Loop body\n});',
                    description: 'ForEach loop'
                }
            ],
            python: [
                {
                    trigger: 'def',
                    code: 'def function_name():\n    """Function docstring"""\n    pass',
                    description: 'Function definition'
                },
                {
                    trigger: 'class',
                    code: 'class ClassName:\n    """Class docstring"""\n    def __init__(self):\n        pass',
                    description: 'Class definition'
                },
                {
                    trigger: 'try',
                    code: 'try:\n    # Code that might raise exception\n    pass\nexcept Exception as e:\n    # Exception handling\n    pass',
                    description: 'Try-except block'
                },
                {
                    trigger: 'if',
                    code: 'if condition:\n    pass',
                    description: 'If statement'
                },
                {
                    trigger: 'for',
                    code: 'for item in iterable:\n    pass',
                    description: 'For loop'
                }
            ]
        };
        
        return templates[language] || [];
    }

    matchesTemplate(beforeCursor, trigger) {
        const words = beforeCursor.trim().split(/\s+/);
        return words.includes(trigger) || beforeCursor.endsWith(trigger);
    }

    showSuggestions(suggestions, cm, cursor) {
        // Clear existing suggestions
        this.clearSuggestions();
        
        // Create suggestion popup
        const popup = document.createElement('div');
        popup.className = 'copilot-suggestions';
        popup.id = 'copilot-suggestions';
        
        suggestions.forEach((suggestion, index) => {
            const item = document.createElement('div');
            item.className = `copilot-suggestion-item ${index === 0 ? 'selected' : ''}`;
            item.innerHTML = `
                <div class="copilot-suggestion-content">
                    <span class="copilot-suggestion-text">${this.escapeHtml(suggestion.text)}</span>
                    <span class="copilot-suggestion-type">${suggestion.type}</span>
                </div>
                <div class="copilot-suggestion-description">${suggestion.description}</div>
            `;
            
            item.addEventListener('click', () => {
                this.acceptSuggestion(suggestion, cm, cursor);
            });
            
            popup.appendChild(item);
        });
        
        // Position popup
        const editorElement = cm.getWrapperElement();
        const rect = editorElement.getBoundingClientRect();
        const lineHeight = cm.defaultTextHeight();
        const charWidth = cm.defaultCharWidth();
        
        popup.style.position = 'absolute';
        popup.style.left = `${rect.left + cursor.ch * charWidth}px`;
        popup.style.top = `${rect.top + (cursor.line + 1) * lineHeight}px`;
        popup.style.zIndex = '10000';
        
        document.body.appendChild(popup);
        
        // Store current suggestion
        this.currentSuggestion = suggestions[0];
        
        // Handle keyboard navigation
        this.setupSuggestionNavigation(popup, suggestions, cm, cursor);
    }

    setupSuggestionNavigation(popup, suggestions, cm, cursor) {
        let selectedIndex = 0;
        
        const updateSelection = () => {
            const items = popup.querySelectorAll('.copilot-suggestion-item');
            items.forEach((item, index) => {
                item.classList.toggle('selected', index === selectedIndex);
            });
            this.currentSuggestion = suggestions[selectedIndex];
        };
        
        const handleKeydown = (e) => {
            if (!document.getElementById('copilot-suggestions')) return;
            
            switch (e.key) {
                case 'ArrowDown':
                    e.preventDefault();
                    selectedIndex = (selectedIndex + 1) % suggestions.length;
                    updateSelection();
                    break;
                    
                case 'ArrowUp':
                    e.preventDefault();
                    selectedIndex = (selectedIndex - 1 + suggestions.length) % suggestions.length;
                    updateSelection();
                    break;
                    
                case 'Enter':
                case 'Tab':
                    e.preventDefault();
                    this.acceptSuggestion(suggestions[selectedIndex], cm, cursor);
                    break;
                    
                case 'Escape':
                    e.preventDefault();
                    this.clearSuggestions();
                    break;
            }
        };
        
        document.addEventListener('keydown', handleKeydown);
        
        // Store cleanup function
        popup._cleanup = () => {
            document.removeEventListener('keydown', handleKeydown);
        };
    }

    acceptSuggestion(suggestion, cm, cursor) {
        if (!suggestion) return;
        
        const { text, isTemplate } = suggestion;
        
        if (isTemplate) {
            // Insert template with proper indentation
            const line = cm.getLine(cursor.line);
            const indent = line.match(/^\s*/)[0];
            const lines = text.split('\n');
            const indentedLines = lines.map((line, index) => 
                index === 0 ? line : indent + line
            );
            
            cm.replaceRange(indentedLines.join('\n'), cursor, cursor);
        } else {
            // Insert simple suggestion
            cm.replaceRange(text, cursor, cursor);
        }
        
        // Clear suggestions
        this.clearSuggestions();
        
        // Trigger change event
        cm.trigger('change');
    }

    clearSuggestions() {
        const popup = document.getElementById('copilot-suggestions');
        if (popup) {
            if (popup._cleanup) {
                popup._cleanup();
            }
            popup.remove();
        }
        
        this.currentSuggestion = null;
    }

    escapeHtml(text) {
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    }

    // Public API methods
    getSuggestionsForToken(token, cm) {
        const context = this.getContext(cm, cm.getCursor());
        return this.getSuggestions(context);
    }

    toggleEnabled() {
        this.config.enabled = !this.config.enabled;
        this.ide.preferences.copilot = this.config;
        this.ide.savePreferences();
        
        if (this.config.enabled) {
            this.ide.showSuccess('Co-Pilot enabled');
        } else {
            this.ide.showInfo('Co-Pilot disabled');
            this.clearSuggestions();
        }
    }

    setConfiguration(config) {
        this.config = { ...this.config, ...config };
        this.ide.preferences.copilot = this.config;
        this.ide.savePreferences();
    }

    getConfiguration() {
        return { ...this.config };
    }

    // Statistics
    getStatistics() {
        return {
            enabled: this.config.enabled,
            suggestionsGenerated: this.suggestions.length,
            isProcessing: this.isProcessing,
            lastSuggestion: this.currentSuggestion
        };
    }

    // Debug mode
    enableDebugMode() {
        this.debugMode = true;
        console.log('Co-Pilot debug mode enabled');
    }

    disableDebugMode() {
        this.debugMode = false;
        console.log('Co-Pilot debug mode disabled');
    }
}

// Export for use in main application
if (typeof module !== 'undefined' && module.exports) {
    module.exports = AmazonQCopilot;
}
