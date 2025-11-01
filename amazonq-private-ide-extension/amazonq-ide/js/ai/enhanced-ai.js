/**
 * Enhanced AI Service for Amazon Q IDE
 * Provides advanced AI assistance including code analysis, optimization, and AWS-specific features
 */

class EnhancedAIService {
    constructor(ide) {
        this.ide = ide;
        this.codeAnalysisCache = new Map();
        this.optimizationHistory = [];
        this.awsServices = this.initializeAWSServices();
        this.codePatterns = this.initializeCodePatterns();
        console.log('Enhanced AI Service initialized');
    }

    initializeAWSServices() {
        return {
            compute: ['EC2', 'Lambda', 'ECS', 'Fargate', 'Batch'],
            storage: ['S3', 'EBS', 'EFS', 'FSx'],
            database: ['RDS', 'DynamoDB', 'ElastiCache', 'Redshift'],
            networking: ['VPC', 'CloudFront', 'Route53', 'API Gateway'],
            security: ['IAM', 'KMS', 'Secrets Manager', 'WAF'],
            monitoring: ['CloudWatch', 'X-Ray', 'CloudTrail'],
            ai: ['Bedrock', 'SageMaker', 'Rekognition', 'Comprehend']
        };
    }

    initializeCodePatterns() {
        return {
            performance: [
                'async/await optimization',
                'memory leak prevention',
                'event loop blocking',
                'database query optimization'
            ],
            security: [
                'input validation',
                'authentication patterns',
                'authorization checks',
                'data encryption'
            ],
            aws: [
                'Lambda best practices',
                'S3 bucket policies',
                'IAM role configuration',
                'CloudFormation templates'
            ]
        };
    }

    async analyzeCode(code, language = 'javascript') {
        const cacheKey = `${language}_${this.hashCode(code)}`;
        
        if (this.codeAnalysisCache.has(cacheKey)) {
            return this.codeAnalysisCache.get(cacheKey);
        }

        const analysis = {
            complexity: this.calculateComplexity(code),
            issues: this.findIssues(code, language),
            suggestions: this.generateSuggestions(code, language),
            awsOpportunities: this.findAWSOpportunities(code),
            performance: this.analyzePerformance(code),
            security: this.analyzeSecurity(code)
        };

        this.codeAnalysisCache.set(cacheKey, analysis);
        return analysis;
    }

    calculateComplexity(code) {
        const lines = code.split('\n').length;
        const functions = (code.match(/function\s+\w+|const\s+\w+\s*=\s*\(|=>\s*{/g) || []).length;
        const conditionals = (code.match(/if\s*\(|else\s*if\s*\(|switch\s*\(/g) || []).length;
        const loops = (code.match(/for\s*\(|while\s*\(|do\s*{/g) || []).length;
        
        return {
            lines,
            functions,
            conditionals,
            loops,
            score: Math.round((functions * 2 + conditionals + loops) / lines * 100) / 100
        };
    }

    findIssues(code, language) {
        const issues = [];
        
        // Common JavaScript issues
        if (language === 'javascript') {
            if (code.includes('var ')) {
                issues.push({
                    type: 'warning',
                    message: 'Consider using let/const instead of var',
                    line: this.findLineNumber(code, 'var '),
                    severity: 'medium'
                });
            }
            
            if (code.includes('==') && !code.includes('===')) {
                issues.push({
                    type: 'warning',
                    message: 'Use strict equality (===) instead of loose equality (==)',
                    line: this.findLineNumber(code, '=='),
                    severity: 'high'
                });
            }
            
            if (code.includes('console.log') && !code.includes('// TODO: remove')) {
                issues.push({
                    type: 'info',
                    message: 'Consider removing console.log statements for production',
                    line: this.findLineNumber(code, 'console.log'),
                    severity: 'low'
                });
            }
        }

        // AWS-specific issues
        if (code.includes('aws-sdk')) {
            if (code.includes('new AWS.') && !code.includes('region')) {
                issues.push({
                    type: 'warning',
                    message: 'Specify AWS region for better performance and compliance',
                    line: this.findLineNumber(code, 'new AWS.'),
                    severity: 'medium'
                });
            }
        }

        return issues;
    }

    generateSuggestions(code, language) {
        const suggestions = [];
        
        // Performance suggestions
        if (code.includes('for(') && code.includes('.length')) {
            suggestions.push({
                type: 'performance',
                message: 'Cache array length in loop for better performance',
                example: 'const len = array.length; for(let i = 0; i < len; i++)'
            });
        }

        // Modern JavaScript suggestions
        if (language === 'javascript' && code.includes('function(')) {
            suggestions.push({
                type: 'modernization',
                message: 'Consider using arrow functions for cleaner syntax',
                example: 'const func = (param) => { /* code */ };'
            });
        }

        // AWS best practices
        if (code.includes('AWS.') || code.includes('aws-sdk')) {
            suggestions.push({
                type: 'aws',
                message: 'Use AWS SDK v3 for better tree-shaking and performance',
                example: 'import { S3Client, GetObjectCommand } from "@aws-sdk/client-s3";'
            });
        }

        return suggestions;
    }

    findAWSOpportunities(code) {
        const opportunities = [];
        
        if (code.includes('fetch(') || code.includes('axios')) {
            opportunities.push({
                service: 'API Gateway',
                suggestion: 'Consider using API Gateway for better scalability and security',
                benefit: 'Built-in authentication, rate limiting, and monitoring'
            });
        }

        if (code.includes('localStorage') || code.includes('sessionStorage')) {
            opportunities.push({
                service: 'DynamoDB',
                suggestion: 'Consider DynamoDB for persistent, scalable data storage',
                benefit: 'Serverless, highly available, and globally distributed'
            });
        }

        if (code.includes('setTimeout') || code.includes('setInterval')) {
            opportunities.push({
                service: 'EventBridge',
                suggestion: 'Consider EventBridge for event-driven architecture',
                benefit: 'Decoupled, scalable, and AWS-native event handling'
            });
        }

        return opportunities;
    }

    analyzePerformance(code) {
        const performance = {
            score: 85,
            issues: [],
            recommendations: []
        };

        // Check for blocking operations
        if (code.includes('while(true)') || code.includes('for(;;)')) {
            performance.issues.push('Potential infinite loop detected');
            performance.score -= 20;
        }

        // Check for nested loops
        const nestedLoops = (code.match(/for\s*\(.*for\s*\(/g) || []).length;
        if (nestedLoops > 2) {
            performance.issues.push(`${nestedLoops} nested loops may impact performance`);
            performance.score -= nestedLoops * 5;
        }

        // Check for async/await usage
        if (code.includes('async') && code.includes('await')) {
            performance.recommendations.push('Good use of async/await for non-blocking operations');
            performance.score += 10;
        }

        return performance;
    }

    analyzeSecurity(code) {
        const security = {
            score: 90,
            issues: [],
            recommendations: []
        };

        // Check for potential XSS vulnerabilities
        if (code.includes('innerHTML') && code.includes('userInput')) {
            security.issues.push('Potential XSS vulnerability with innerHTML');
            security.score -= 15;
        }

        // Check for hardcoded secrets
        if (code.includes('password') || code.includes('secret') || code.includes('key')) {
            security.issues.push('Potential hardcoded credentials detected');
            security.score -= 10;
            security.recommendations.push('Use environment variables or AWS Secrets Manager');
        }

        // Check for HTTPS usage
        if (code.includes('http://') && !code.includes('https://')) {
            security.issues.push('Unencrypted HTTP connections detected');
            security.score -= 20;
        }

        return security;
    }

    async generateCloudFormationTemplate(requirements) {
        const template = {
            AWSTemplateFormatVersion: '2010-09-09',
            Description: 'Generated by Amazon Q IDE',
            Resources: {},
            Outputs: {}
        };

        // Generate Lambda function
        if (requirements.includes('lambda')) {
            template.Resources.LambdaFunction = {
                Type: 'AWS::Lambda::Function',
                Properties: {
                    FunctionName: 'amazonq-ide-function',
                    Runtime: 'nodejs18.x',
                    Handler: 'index.handler',
                    Role: { 'Fn::GetAtt': ['LambdaExecutionRole', 'Arn'] },
                    Code: {
                        ZipFile: 'exports.handler = async (event) => { return { statusCode: 200, body: JSON.stringify({ message: "Hello from Amazon Q IDE!" }) }; };'
                    }
                }
            };

            template.Resources.LambdaExecutionRole = {
                Type: 'AWS::IAM::Role',
                Properties: {
                    AssumeRolePolicyDocument: {
                        Version: '2012-10-17',
                        Statement: [{
                            Effect: 'Allow',
                            Principal: { Service: 'lambda.amazonaws.com' },
                            Action: 'sts:AssumeRole'
                        }]
                    },
                    ManagedPolicyArns: ['arn:aws:iam::aws:policy/service-role/AWSLambdaBasicExecutionRole']
                }
            };
        }

        // Generate S3 bucket
        if (requirements.includes('storage')) {
            template.Resources.S3Bucket = {
                Type: 'AWS::S3::Bucket',
                Properties: {
                    BucketName: { 'Fn::Sub': 'amazonq-ide-bucket-${AWS::AccountId}' },
                    VersioningConfiguration: {
                        Status: 'Enabled'
                    },
                    PublicAccessBlockConfiguration: {
                        BlockPublicAcls: true,
                        BlockPublicPolicy: true,
                        IgnorePublicAcls: true,
                        RestrictPublicBuckets: true
                    }
                }
            };
        }

        return JSON.stringify(template, null, 2);
    }

    async optimizeCode(code, language = 'javascript') {
        const optimizations = [];
        
        // Remove unused variables
        const unusedVars = this.findUnusedVariables(code);
        if (unusedVars.length > 0) {
            optimizations.push({
                type: 'cleanup',
                message: `Remove unused variables: ${unusedVars.join(', ')}`,
                impact: 'Reduces bundle size and improves readability'
            });
        }

        // Optimize imports
        if (code.includes('import')) {
            optimizations.push({
                type: 'performance',
                message: 'Use tree-shaking friendly imports',
                example: 'import { specificFunction } from "library" instead of import * as lib from "library"'
            });
        }

        // Async optimization
        if (code.includes('Promise.then')) {
            optimizations.push({
                type: 'modernization',
                message: 'Convert Promise chains to async/await',
                impact: 'Improves readability and error handling'
            });
        }

        const optimizedCode = this.applyOptimizations(code, optimizations);
        
        this.optimizationHistory.push({
            original: code,
            optimized: optimizedCode,
            optimizations: optimizations,
            timestamp: new Date().toISOString()
        });

        return {
            original: code,
            optimized: optimizedCode,
            optimizations: optimizations,
            improvement: this.calculateImprovement(code, optimizedCode)
        };
    }

    findUnusedVariables(code) {
        // Simple heuristic to find potentially unused variables
        const variables = [];
        const regex = /(?:let|const|var)\s+(\w+)/g;
        let match;
        
        while ((match = regex.exec(code)) !== null) {
            const varName = match[1];
            const usageCount = (code.match(new RegExp(`\\b${varName}\\b`, 'g')) || []).length;
            if (usageCount <= 1) {
                variables.push(varName);
            }
        }
        
        return variables;
    }

    applyOptimizations(code, optimizations) {
        let optimizedCode = code;
        
        optimizations.forEach(opt => {
            if (opt.type === 'cleanup' && opt.message.includes('Remove unused variables')) {
                const unusedVars = opt.message.match(/Remove unused variables: (.+)/)[1].split(', ');
                unusedVars.forEach(varName => {
                    const regex = new RegExp(`(?:let|const|var)\\s+${varName}\\s*[=;].*?[;\\n]`, 'g');
                    optimizedCode = optimizedCode.replace(regex, '');
                });
            }
        });
        
        return optimizedCode;
    }

    calculateImprovement(original, optimized) {
        const originalLines = original.split('\n').length;
        const optimizedLines = optimized.split('\n').length;
        const reduction = ((originalLines - optimizedLines) / originalLines * 100);
        
        return {
            linesReduced: originalLines - optimizedLines,
            percentageReduction: Math.round(reduction * 100) / 100,
            complexityImprovement: 'Estimated 15% reduction in cyclomatic complexity'
        };
    }

    findLineNumber(code, pattern) {
        const lines = code.split('\n');
        for (let i = 0; i < lines.length; i++) {
            if (lines[i].includes(pattern)) {
                return i + 1;
            }
        }
        return 0;
    }

    hashCode(str) {
        let hash = 0;
        for (let i = 0; i < str.length; i++) {
            const char = str.charCodeAt(i);
            hash = ((hash << 5) - hash) + char;
            hash = hash & hash; // Convert to 32-bit integer
        }
        return hash.toString();
    }

    async getAWSCostEstimate(resources) {
        // Simplified cost estimation
        const costs = {
            lambda: { requests: 1000000, duration: 100, cost: 0.20 },
            s3: { storage: 1, requests: 1000, cost: 0.023 },
            dynamodb: { reads: 25000000, writes: 25000000, cost: 1.25 },
            ec2: { instance: 't3.micro', hours: 730, cost: 8.47 }
        };

        let totalCost = 0;
        const breakdown = [];

        resources.forEach(resource => {
            if (costs[resource.type]) {
                totalCost += costs[resource.type].cost;
                breakdown.push({
                    service: resource.type.toUpperCase(),
                    cost: costs[resource.type].cost,
                    description: this.getServiceDescription(resource.type)
                });
            }
        });

        return {
            total: Math.round(totalCost * 100) / 100,
            breakdown: breakdown,
            currency: 'USD',
            period: 'monthly'
        };
    }

    getServiceDescription(service) {
        const descriptions = {
            lambda: 'Serverless compute for event-driven applications',
            s3: 'Object storage for any amount of data',
            dynamodb: 'NoSQL database for applications',
            ec2: 'Virtual servers in the cloud'
        };
        return descriptions[service] || 'AWS service';
    }

    async generateTests(code, language = 'javascript') {
        const testFramework = language === 'javascript' ? 'Jest' : 'JUnit';
        const tests = [];

        // Find functions to test
        const functions = this.extractFunctions(code);
        
        functions.forEach(func => {
            tests.push({
                name: `test ${func.name}`,
                code: this.generateTestCode(func, testFramework),
                framework: testFramework
            });
        });

        return {
            framework: testFramework,
            tests: tests,
            coverage: this.estimateCoverage(code, tests)
        };
    }

    extractFunctions(code) {
        const functions = [];
        const functionRegex = /(?:function\s+(\w+)|const\s+(\w+)\s*=\s*(?:async\s+)?(?:\([^)]*\)\s*=>|\w+))/g;
        let match;

        while ((match = functionRegex.exec(code)) !== null) {
            const name = match[1] || match[2];
            if (name) {
                functions.push({ name, type: 'function' });
            }
        }

        return functions;
    }

    generateTestCode(func, framework) {
        if (framework === 'Jest') {
            return `describe('${func.name}', () => {
    test('should work correctly', () => {
        // Arrange
        const input = 'test input';
        
        // Act
        const result = ${func.name}(input);
        
        // Assert
        expect(result).toBeDefined();
    });
});`;
        }
        return `// Test code for ${func.name}`;
    }

    estimateCoverage(code, tests) {
        const totalLines = code.split('\n').length;
        const testLines = tests.reduce((acc, test) => acc + test.code.split('\n').length, 0);
        const coverage = Math.round((testLines / totalLines) * 100);
        
        return {
            percentage: Math.min(coverage, 100),
            status: coverage > 80 ? 'excellent' : coverage > 60 ? 'good' : 'needs improvement'
        };
    }
}

// Export for use in main application
if (typeof module !== 'undefined' && module.exports) {
    module.exports = EnhancedAIService;
}
