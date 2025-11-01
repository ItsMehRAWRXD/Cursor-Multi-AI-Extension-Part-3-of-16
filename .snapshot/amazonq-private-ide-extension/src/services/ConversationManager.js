const BaseService = require('../core/BaseService');

class ConversationManager extends BaseService {
    constructor(dependencies) {
        super(dependencies);
        this.conversations = new Map();
        this.maxHistorySize = this.config.maxHistorySize || 50;
    }

    addMessage(message, conversationId = 'default') {
        if (!this.conversations.has(conversationId)) {
            this.conversations.set(conversationId, []);
        }
        
        const history = this.conversations.get(conversationId);
        history.push(message);
        
        if (history.length > this.maxHistorySize) {
            history.shift();
        }
        
        this.emit('conversation:message', { conversationId, message });
    }

    getHistory(conversationId = 'default') {
        return this.conversations.get(conversationId) || [];
    }

    clearHistory(conversationId = 'default') {
        this.conversations.delete(conversationId);
        this.emit('conversation:cleared', { conversationId });
    }
}

module.exports = ConversationManager;
