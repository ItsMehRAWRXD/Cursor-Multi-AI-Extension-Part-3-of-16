class WhiteLabelManager {
    constructor() {
        this.branding = {
            name: 'Amazon Q IDE',
            logo: '/assets/logo.png',
            primaryColor: '#ff9900',
            secondaryColor: '#232f3e'
        };
    }

    setBranding(config) {
        Object.assign(this.branding, config);
        this.applyBranding();
    }

    applyBranding() {
        if (typeof document !== 'undefined') {
            document.documentElement.style.setProperty('--primary-color', this.branding.primaryColor);
            document.documentElement.style.setProperty('--secondary-color', this.branding.secondaryColor);
            document.title = this.branding.name;
        }
    }

    getBranding() {
        return this.branding;
    }
}

if (typeof module !== 'undefined' && module.exports) {
    module.exports = WhiteLabelManager;
}
