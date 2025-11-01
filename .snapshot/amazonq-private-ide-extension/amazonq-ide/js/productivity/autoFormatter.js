/**
 * Automatic Code Formatter - Hidden Power Feature
 * Intelligent code formatting with language-specific rules and AWS best practices
 */

class AutoFormatter {
    constructor(ide) {
        this.ide = ide;
        this.formattingRules = new Map();
        this.formattingHistory = [];
        this.autoFormatEnabled = true;
        this.formattingOptions = {
            javascript: {
                indentSize: 2,
                useSpaces: true,
                quoteStyle: 'single',
                semicolons: true,
                trailingCommas: true,
                maxLineLength: 100,
                awsSpecific: {
                    lambdaFormatting: true,
                    cloudformationFormatting: true,
                    iamPolicyFormatting: true
                }
            },
            python: {
                indentSize: 4,
                useSpaces: true,
                quoteStyle: 'double',
                maxLineLength: 88,
                awsSpecific: {
                    boto3Formatting: true,
                    lambdaFormatting: true
                }
            },
            yaml: {
                indentSize: 2,
                useSpaces: true,
                maxLineLength: 120,
                awsSpecific: {
                    cloudformationFormatting: true,
                    samFormatting: true
                }
            },
            json: {
                indentSize: 2,
                useSpaces: true,
                maxLineLength: 120,
                awsSpecific: {
                    iamPolicyFormatting: true,
                    cloudformationFormatting: true
                }
            }
        };
        
        this.initialize();
    }

    initialize() {
        console.log('Auto Formatter initialized - Hidden power feature activated');
        this.setupFormattingRules();
        this.setupEventListeners();
        this.setupKeyboardShortcuts();
    }

    setupFormattingRules() {
        // JavaScript formatting rules
        this.formattingRules.set('javascript', {
            // AWS Lambda function formatting
            lambdaFunction: {
                pattern: /exports\.handler\s*=\s*async\s*\(\s*event\s*,\s*context\s*\)\s*=>/,
                format: (match) => {
                    return `exports.handler = async (event, context) => {
    try {
        // Your Lambda logic here
        return {
            statusCode: 200,
            body: JSON.stringify({
                message: 'Hello from Lambda!'
            })
        };
    } catch (error) {
        console.error('Error:', error);
        return {
            statusCode: 500,
            body: JSON.stringify({
                error: error.message
            })
        };
    }
};`;
                }
            },
            
            // AWS SDK client formatting
            awsClient: {
                pattern: /const\s+\w+\s*=\s*new\s+AWS\.\w+\(/,
                format: (match) => {
                    return match.replace(/new\s+AWS\.(\w+)\(/, 'new AWS.$1({\n    region: process.env.AWS_REGION || \'us-east-1\'\n})');
                }
            },
            
            // CloudFormation resource formatting
            cloudformationResource: {
                pattern: /Resources:\s*\n\s*\w+:/,
                format: (match) => {
                    return match.replace(/(\w+):\s*$/, '$1:\n    Type: AWS::Service::Resource\n    Properties:\n      # Add properties here');
                }
            }
        });

        // Python formatting rules
        this.formattingRules.set('python', {
            // AWS Lambda function formatting
            lambdaFunction: {
                pattern: /def\s+lambda_handler\s*\(\s*event\s*,\s*context\s*\):/,
                format: (match) => {
                    return `def lambda_handler(event, context):
    """
    AWS Lambda handler function
    """
    try:
        # Your Lambda logic here
        return {
            'statusCode': 200,
            'body': json.dumps({
                'message': 'Hello from Lambda!'
            })
        }
    except Exception as e:
        logger.error(f'Error: {str(e)}')
        return {
            'statusCode': 500,
            'body': json.dumps({
                'error': str(e)
            })
        }`;
                }
            },
            
            // Boto3 client formatting
            boto3Client: {
                pattern: /client\s*=\s*boto3\.client\s*\(\s*['"]([^'"]+)['"]\s*\)/,
                format: (match, service) => {
                    return `client = boto3.client(
    '${service}',
    region_name=os.environ.get('AWS_REGION', 'us-east-1')
)`;
                }
            }
        });

        // YAML formatting rules
        this.formattingRules.set('yaml', {
            // CloudFormation template formatting
            cloudformationTemplate: {
                pattern: /AWSTemplateFormatVersion:/,
                format: (match) => {
                    return `AWSTemplateFormatVersion: '2010-09-09'
Description: 'AWS CloudFormation Template'
Parameters:
  # Add parameters here
Resources:
  # Add resources here
Outputs:
  # Add outputs here`;
                }
            },
            
            // SAM template formatting
            samTemplate: {
                pattern: /Transform:\s*AWS::Serverless-2016-10-31/,
                format: (match) => {
                    return `Transform: AWS::Serverless-2016-10-31
Globals:
  Function:
    Timeout: 30
    Runtime: nodejs18.x
    Environment:
      Variables:
        # Add environment variables here
Resources:
  # Add resources here`;
                }
            }
        });

        // JSON formatting rules
        this.formattingRules.set('json', {
            // IAM policy formatting
            iamPolicy: {
                pattern: /"Version":\s*"2012-10-17"/,
                format: (match) => {
                    return `{
    "Version": "2012-10-17",
    "Statement": [
        {
            "Effect": "Allow",
            "Action": [
                "logs:CreateLogGroup",
                "logs:CreateLogStream",
                "logs:PutLogEvents"
            ],
            "Resource": "arn:aws:logs:*:*:*"
        }
    ]
}`;
                }
            }
        });
    }

    setupEventListeners() {
        if (this.ide.editor) {
            // Format on save
            this.ide.editor.on('beforeSave', () => {
                if (this.autoFormatEnabled) {
                    this.formatCode();
                }
            });

            // Format on paste
            this.ide.editor.on('paste', () => {
                setTimeout(() => {
                    if (this.autoFormatEnabled) {
                        this.formatSelection();
                    }
                }, 100);
            });
        }
    }

    setupKeyboardShortcuts() {
        document.addEventListener('keydown', (e) => {
            if (e.ctrlKey && e.shiftKey && e.key === 'F') {
                e.preventDefault();
                this.formatCode();
            }
            
            if (e.ctrlKey && e.altKey && e.key === 'F') {
                e.preventDefault();
                this.formatSelection();
            }
        });
    }

    formatCode() {
        if (!this.ide.editor) return;
        
        const language = this.detectLanguage();
        const code = this.ide.editor.getValue();
        
        if (!code.trim()) return;
        
        const formattedCode = this.applyFormattingRules(code, language);
        
        if (formattedCode !== code) {
            this.ide.editor.setValue(formattedCode);
            this.addToHistory('format-all', language, code, formattedCode);
            this.ide.showSuccess('Code formatted successfully');
        }
    }

    formatSelection() {
        if (!this.ide.editor) return;
        
        const selection = this.ide.editor.getSelection();
        if (!selection) return;
        
        const language = this.detectLanguage();
        const formattedSelection = this.applyFormattingRules(selection, language);
        
        if (formattedSelection !== selection) {
            this.ide.editor.replaceSelection(formattedSelection);
            this.addToHistory('format-selection', language, selection, formattedSelection);
            this.ide.showSuccess('Selection formatted successfully');
        }
    }

    applyFormattingRules(code, language) {
        let formattedCode = code;
        
        // Apply language-specific formatting
        const rules = this.formattingRules.get(language);
        if (rules) {
            Object.values(rules).forEach(rule => {
                if (rule.pattern.test(formattedCode)) {
                    formattedCode = formattedCode.replace(rule.pattern, rule.format);
                }
            });
        }
        
        // Apply general formatting rules
        formattedCode = this.applyGeneralFormatting(formattedCode, language);
        
        // Apply AWS-specific formatting
        formattedCode = this.applyAWSFormatting(formattedCode, language);
        
        return formattedCode;
    }

    applyGeneralFormatting(code, language) {
        const options = this.formattingOptions[language] || this.formattingOptions.javascript;
        
        // Fix indentation
        code = this.fixIndentation(code, options.indentSize, options.useSpaces);
        
        // Fix line length
        if (options.maxLineLength) {
            code = this.fixLineLength(code, options.maxLineLength);
        }
        
        // Fix quotes
        if (options.quoteStyle) {
            code = this.fixQuotes(code, options.quoteStyle);
        }
        
        // Fix semicolons (for JavaScript)
        if (language === 'javascript' && options.semicolons) {
            code = this.fixSemicolons(code);
        }
        
        // Fix trailing commas (for JavaScript)
        if (language === 'javascript' && options.trailingCommas) {
            code = this.fixTrailingCommas(code);
        }
        
        return code;
    }

    applyAWSFormatting(code, language) {
        const options = this.formattingOptions[language];
        if (!options || !options.awsSpecific) return code;
        
        // Format Lambda functions
        if (options.awsSpecific.lambdaFormatting) {
            code = this.formatLambdaFunctions(code, language);
        }
        
        // Format CloudFormation templates
        if (options.awsSpecific.cloudformationFormatting) {
            code = this.formatCloudFormation(code, language);
        }
        
        // Format IAM policies
        if (options.awsSpecific.iamPolicyFormatting) {
            code = this.formatIAMPolicies(code, language);
        }
        
        // Format Boto3 code (Python)
        if (options.awsSpecific.boto3Formatting && language === 'python') {
            code = this.formatBoto3Code(code);
        }
        
        return code;
    }

    fixIndentation(code, indentSize, useSpaces) {
        const lines = code.split('\n');
        const indent = useSpaces ? ' '.repeat(indentSize) : '\t';
        
        return lines.map((line, index) => {
            // Skip empty lines
            if (!line.trim()) return line;
            
            // Calculate current indentation level
            const currentIndent = line.match(/^(\s*)/)[1];
            const currentLevel = currentIndent.length / (useSpaces ? indentSize : 1);
            
            // Apply consistent indentation
            const newIndent = indent.repeat(Math.max(0, currentLevel));
            
            return newIndent + line.trim();
        }).join('\n');
    }

    fixLineLength(code, maxLength) {
        const lines = code.split('\n');
        
        return lines.map(line => {
            if (line.length <= maxLength) return line;
            
            // Try to break long lines intelligently
            return this.breakLongLine(line, maxLength);
        }).join('\n');
    }

    breakLongLine(line, maxLength) {
        // Find good break points (commas, operators, etc.)
        const breakPoints = [',', '&&', '||', '+', '-', '=', '=>', 'function', 'if', 'for', 'while'];
        
        for (let i = maxLength; i > 0; i--) {
            if (breakPoints.includes(line[i])) {
                const before = line.substring(0, i + 1);
                const after = line.substring(i + 1).trim();
                
                // Add proper indentation for continuation
                const indent = ' '.repeat(4);
                return before + '\n' + indent + after;
            }
        }
        
        // If no good break point found, break at max length
        return line.substring(0, maxLength) + '\n' + ' '.repeat(4) + line.substring(maxLength);
    }

    fixQuotes(code, quoteStyle) {
        const targetQuote = quoteStyle === 'single' ? "'" : '"';
        const otherQuote = quoteStyle === 'single' ? '"' : "'";
        
        // Simple quote replacement (more sophisticated logic could be added)
        return code.replace(new RegExp(otherQuote, 'g'), targetQuote);
    }

    fixSemicolons(code) {
        // Add semicolons where missing (simple implementation)
        return code
            .replace(/([^;}])\n/g, '$1;\n')
            .replace(/([^;}])\s*$/g, '$1;');
    }

    fixTrailingCommas(code) {
        // Add trailing commas in objects and arrays
        return code
            .replace(/([^,}])\n\s*}/g, '$1,\n}')
            .replace(/([^,])\n\s*]/g, '$1,\n]');
    }

    formatLambdaFunctions(code, language) {
        if (language === 'javascript') {
            // Format JavaScript Lambda functions
            return code.replace(
                /exports\.handler\s*=\s*async\s*\(\s*event\s*,\s*context\s*\)\s*=>\s*{/g,
                `exports.handler = async (event, context) => {
    try {
        // Lambda function body
        return {
            statusCode: 200,
            body: JSON.stringify({
                message: 'Success'
            })
        };
    } catch (error) {
        console.error('Error:', error);
        return {
            statusCode: 500,
            body: JSON.stringify({
                error: error.message
            })
        };
    }
};`
            );
        } else if (language === 'python') {
            // Format Python Lambda functions
            return code.replace(
                /def\s+lambda_handler\s*\(\s*event\s*,\s*context\s*\):/g,
                `def lambda_handler(event, context):
    """
    AWS Lambda handler function
    """
    try:
        # Lambda function body
        return {
            'statusCode': 200,
            'body': json.dumps({
                'message': 'Success'
            })
        }
    except Exception as e:
        logger.error(f'Error: {str(e)}')
        return {
            'statusCode': 500,
            'body': json.dumps({
                'error': str(e)
            })
        }`
            );
        }
        
        return code;
    }

    formatCloudFormation(code, language) {
        if (language === 'yaml') {
            // Format CloudFormation YAML templates
            return code.replace(
                /AWSTemplateFormatVersion:\s*'2010-09-09'/g,
                `AWSTemplateFormatVersion: '2010-09-09'
Description: 'AWS CloudFormation Template'

Parameters:
  # Add parameters here

Resources:
  # Add resources here

Outputs:
  # Add outputs here`
            );
        } else if (language === 'json') {
            // Format CloudFormation JSON templates
            return code.replace(
                /"AWSTemplateFormatVersion":\s*"2010-09-09"/g,
                `{
    "AWSTemplateFormatVersion": "2010-09-09",
    "Description": "AWS CloudFormation Template",
    "Parameters": {
        // Add parameters here
    },
    "Resources": {
        // Add resources here
    },
    "Outputs": {
        // Add outputs here
    }
}`
            );
        }
        
        return code;
    }

    formatIAMPolicies(code, language) {
        if (language === 'json') {
            // Format IAM policies
            return code.replace(
                /"Version":\s*"2012-10-17"/g,
                `{
    "Version": "2012-10-17",
    "Statement": [
        {
            "Effect": "Allow",
            "Action": [
                "logs:CreateLogGroup",
                "logs:CreateLogStream",
                "logs:PutLogEvents"
            ],
            "Resource": "arn:aws:logs:*:*:*"
        }
    ]
}`
            );
        }
        
        return code;
    }

    formatBoto3Code(code) {
        // Format Boto3 client initialization
        return code.replace(
            /client\s*=\s*boto3\.client\s*\(\s*['"]([^'"]+)['"]\s*\)/g,
            (match, service) => {
                return `client = boto3.client(
    '${service}',
    region_name=os.environ.get('AWS_REGION', 'us-east-1')
)`;
            }
        );
    }

    detectLanguage() {
        if (!this.ide.editor) return 'javascript';
        
        const mode = this.ide.editor.getOption('mode');
        if (typeof mode === 'string') {
            return mode;
        }
        
        // Try to detect from file extension
        if (this.ide.activeTab && this.ide.activeTab.filePath) {
            const extension = this.ide.activeTab.filePath.split('.').pop().toLowerCase();
            const extensionMap = {
                'js': 'javascript',
                'jsx': 'javascript',
                'ts': 'typescript',
                'tsx': 'typescript',
                'py': 'python',
                'yaml': 'yaml',
                'yml': 'yaml',
                'json': 'json',
                'html': 'html',
                'css': 'css',
                'scss': 'scss',
                'less': 'less'
            };
            
            return extensionMap[extension] || 'javascript';
        }
        
        return 'javascript';
    }

    addToHistory(action, language, originalCode, formattedCode) {
        this.formattingHistory.unshift({
            action: action,
            language: language,
            originalCode: originalCode,
            formattedCode: formattedCode,
            timestamp: new Date().toISOString()
        });
        
        // Keep only last 50 formatting actions
        if (this.formattingHistory.length > 50) {
            this.formattingHistory = this.formattingHistory.slice(0, 50);
        }
        
        this.saveHistory();
    }

    saveHistory() {
        localStorage.setItem('amazonq-ide-formatting-history', JSON.stringify(this.formattingHistory));
    }

    loadHistory() {
        const stored = localStorage.getItem('amazonq-ide-formatting-history');
        if (stored) {
            this.formattingHistory = JSON.parse(stored);
        }
    }

    undoLastFormat() {
        if (this.formattingHistory.length === 0) return;
        
        const lastFormat = this.formattingHistory[0];
        
        if (this.ide.editor) {
            this.ide.editor.setValue(lastFormat.originalCode);
            this.formattingHistory.shift();
            this.saveHistory();
            this.ide.showSuccess('Last format undone');
        }
    }

    // Public API methods
    setAutoFormatEnabled(enabled) {
        this.autoFormatEnabled = enabled;
        this.ide.showInfo(`Auto-formatting ${enabled ? 'enabled' : 'disabled'}`);
    }

    isAutoFormatEnabled() {
        return this.autoFormatEnabled;
    }

    getFormattingOptions(language) {
        return this.formattingOptions[language] || this.formattingOptions.javascript;
    }

    setFormattingOptions(language, options) {
        this.formattingOptions[language] = { ...this.formattingOptions[language], ...options };
        this.ide.showSuccess(`Formatting options updated for ${language}`);
    }

    getFormattingHistory() {
        return [...this.formattingHistory];
    }

    clearFormattingHistory() {
        this.formattingHistory = [];
        this.saveHistory();
        this.ide.showInfo('Formatting history cleared');
    }

    formatSpecificPattern(pattern, replacement) {
        if (!this.ide.editor) return;
        
        const code = this.ide.editor.getValue();
        const regex = new RegExp(pattern, 'g');
        
        if (regex.test(code)) {
            const formattedCode = code.replace(regex, replacement);
            this.ide.editor.setValue(formattedCode);
            this.addToHistory('pattern-replace', this.detectLanguage(), code, formattedCode);
            this.ide.showSuccess('Pattern formatted successfully');
        } else {
            this.ide.showWarning('Pattern not found in code');
        }
    }

    // Advanced formatting features
    formatImportStatements() {
        if (!this.ide.editor) return;
        
        const code = this.ide.editor.getValue();
        const language = this.detectLanguage();
        
        if (language === 'javascript') {
            const formattedCode = this.formatJavaScriptImports(code);
            if (formattedCode !== code) {
                this.ide.editor.setValue(formattedCode);
                this.ide.showSuccess('Import statements formatted');
            }
        } else if (language === 'python') {
            const formattedCode = this.formatPythonImports(code);
            if (formattedCode !== code) {
                this.ide.editor.setValue(formattedCode);
                this.ide.showSuccess('Import statements formatted');
            }
        }
    }

    formatJavaScriptImports(code) {
        const lines = code.split('\n');
        const imports = [];
        const otherLines = [];
        
        lines.forEach(line => {
            if (line.trim().startsWith('import ') || line.trim().startsWith('require(')) {
                imports.push(line);
            } else {
                otherLines.push(line);
            }
        });
        
        // Sort imports
        imports.sort();
        
        // Combine imports with proper spacing
        const formattedImports = imports.join('\n');
        const formattedOthers = otherLines.join('\n');
        
        return formattedImports + (imports.length > 0 && otherLines.length > 0 ? '\n\n' : '') + formattedOthers;
    }

    formatPythonImports(code) {
        const lines = code.split('\n');
        const imports = [];
        const otherLines = [];
        
        lines.forEach(line => {
            if (line.trim().startsWith('import ') || line.trim().startsWith('from ')) {
                imports.push(line);
            } else {
                otherLines.push(line);
            }
        });
        
        // Sort imports
        imports.sort();
        
        // Combine imports with proper spacing
        const formattedImports = imports.join('\n');
        const formattedOthers = otherLines.join('\n');
        
        return formattedImports + (imports.length > 0 && otherLines.length > 0 ? '\n\n' : '') + formattedOthers;
    }
}

// Export for use in main application
if (typeof module !== 'undefined' && module.exports) {
    module.exports = AutoFormatter;
}
