/**
 * Performance optimization utilities
 */
class PerformanceUtils {
    /**
     * Virtual scroll for large lists
     * @param {HTMLElement} container - Container element
     * @param {Array} items - Items to render
     * @param {Function} renderItem - Function to render each item
     * @param {number} itemHeight - Height of each item
     */
    static virtualScroll(container, items, renderItem, itemHeight = 30) {
        if (!container) return;

        const visibleCount = Math.ceil(container.clientHeight / itemHeight);
        const totalHeight = items.length * itemHeight;

        container.style.height = totalHeight + 'px';
        container.style.position = 'relative';

        const render = () => {
            const scrollTop = container.scrollTop;
            const startIndex = Math.floor(scrollTop / itemHeight);
            const endIndex = Math.min(startIndex + visibleCount + 1, items.length);

            container.innerHTML = '';

            for (let i = startIndex; i < endIndex; i++) {
                const item = renderItem(items[i], i);
                item.style.position = 'absolute';
                item.style.top = (i * itemHeight) + 'px';
                container.appendChild(item);
            }
        };

        container.addEventListener('scroll', render);
        render();
    }

    /**
     * Lazy load images
     * @param {string} selector - Image selector
     */
    static lazyLoadImages(selector = 'img[data-src]') {
        const images = document.querySelectorAll(selector);
        
        const observer = new IntersectionObserver((entries) => {
            entries.forEach(entry => {
                if (entry.isIntersecting) {
                    const img = entry.target;
                    img.src = img.dataset.src;
                    observer.unobserve(img);
                }
            });
        });

        images.forEach(img => observer.observe(img));
    }

    /**
     * Debounce function calls
     * @param {Function} fn - Function to debounce
     * @param {number} delay - Delay in ms
     * @returns {Function}
     */
    static debounce(fn, delay = 300) {
        let timeout;
        return function(...args) {
            clearTimeout(timeout);
            timeout = setTimeout(() => fn.apply(this, args), delay);
        };
    }

    /**
     * Throttle function calls
     * @param {Function} fn - Function to throttle
     * @param {number} limit - Limit in ms
     * @returns {Function}
     */
    static throttle(fn, limit = 100) {
        let inThrottle;
        return function(...args) {
            if (!inThrottle) {
                fn.apply(this, args);
                inThrottle = true;
                setTimeout(() => inThrottle = false, limit);
            }
        };
    }

    /**
     * Create web worker for heavy tasks
     * @param {Function} fn - Function to run in worker
     * @returns {Worker}
     */
    static createWorker(fn) {
        const blob = new Blob([`(${fn.toString()})()`], { type: 'application/javascript' });
        const url = URL.createObjectURL(blob);
        return new Worker(url);
    }
}

if (typeof module !== 'undefined' && module.exports) {
    module.exports = PerformanceUtils;
}
