class LambdaManager {
    constructor() {
        this.functions = [];
    }

    async listFunctions() {
        const response = await fetch('/api/aws/lambda/list');
        const data = await response.json();
        this.functions = data.functions || [];
        return this.functions;
    }

    async invokeFunction(functionName, payload = {}) {
        const response = await fetch('/api/aws/lambda/invoke', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ functionName, payload })
        });
        return response.json();
    }

    async deployFunction(functionName, code, runtime = 'nodejs18.x') {
        const response = await fetch('/api/aws/lambda/deploy', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ functionName, code, runtime })
        });
        return response.json();
    }

    async updateFunction(functionName, code) {
        const response = await fetch('/api/aws/lambda/update', {
            method: 'PUT',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ functionName, code })
        });
        return response.json();
    }

    async deleteFunction(functionName) {
        const response = await fetch(`/api/aws/lambda/delete/${functionName}`, {
            method: 'DELETE'
        });
        return response.json();
    }

    async getLogs(functionName, limit = 100) {
        const response = await fetch(`/api/aws/lambda/logs/${functionName}?limit=${limit}`);
        return response.json();
    }
}

if (typeof module !== 'undefined' && module.exports) {
    module.exports = LambdaManager;
}
