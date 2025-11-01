const express = require('express');
const axios = require('axios');
const cors = require('cors');
const path = require('path');

const app = express();
app.use(cors());
app.use(express.json());
app.use(express.static('.'));

// Real-Debrid API endpoints
const RD_API = 'https://api.real-debrid.com/rest/1.0';

// Jackett API (local torrent indexer)
const JACKETT_API = 'http://localhost:9117/api/v2.0/indexers/all/results';
const JACKETT_KEY = 'your_jackett_api_key'; // Configure in Jackett

// TMDB for metadata
const TMDB_API = 'https://api.themoviedb.org/3';
const TMDB_KEY = 'your_tmdb_api_key'; // Get from themoviedb.org

// Search torrents via Jackett
app.get('/api/search', async (req, res) => {
    try {
        const { query, category } = req.query;
        
        const response = await axios.get(JACKETT_API, {
            params: {
                apikey: JACKETT_KEY,
                Query: query,
                Category: category || '2000,5000', // Movies, TV
                Tracker: 'all'
            },
            timeout: 10000
        });
        
        const results = response.data.Results.map(item => ({
            title: item.Title,
            size: item.Size,
            seeders: item.Seeders,
            magnet: item.MagnetUri,
            category: item.CategoryDesc,
            tracker: item.Tracker
        }));
        
        res.json(results);
    } catch (error) {
        console.error('Jackett search failed:', error.message);
        res.status(500).json({ error: 'Search failed' });
    }
});

// Add magnet to Real-Debrid
app.post('/api/debrid/add', async (req, res) => {
    try {
        const { magnet, apiKey } = req.body;
        
        // Add magnet to Real-Debrid
        const addResponse = await axios.post(`${RD_API}/torrents/addMagnet`, 
            `magnet=${encodeURIComponent(magnet)}`,
            {
                headers: {
                    'Authorization': `Bearer ${apiKey}`,
                    'Content-Type': 'application/x-www-form-urlencoded'
                }
            }
        );
        
        const torrentId = addResponse.data.id;
        
        // Get torrent info
        const infoResponse = await axios.get(`${RD_API}/torrents/info/${torrentId}`, {
            headers: { 'Authorization': `Bearer ${apiKey}` }
        });
        
        // Select all files
        if (infoResponse.data.status === 'waiting_files_selection') {
            await axios.post(`${RD_API}/torrents/selectFiles/${torrentId}`, 'files=all', {
                headers: {
                    'Authorization': `Bearer ${apiKey}`,
                    'Content-Type': 'application/x-www-form-urlencoded'
                }
            });
        }
        
        res.json({ id: torrentId, status: infoResponse.data.status });
    } catch (error) {
        console.error('Real-Debrid add failed:', error.message);
        res.status(500).json({ error: 'Failed to add to Real-Debrid' });
    }
});

// Get Real-Debrid download links
app.get('/api/debrid/links/:id', async (req, res) => {
    try {
        const { id } = req.params;
        const { apiKey } = req.query;
        
        const response = await axios.get(`${RD_API}/torrents/info/${id}`, {
            headers: { 'Authorization': `Bearer ${apiKey}` }
        });
        
        const links = response.data.links || [];
        const downloadLinks = [];
        
        for (const link of links) {
            try {
                const unlockResponse = await axios.post(`${RD_API}/unrestrict/link`, 
                    `link=${encodeURIComponent(link)}`,
                    {
                        headers: {
                            'Authorization': `Bearer ${apiKey}`,
                            'Content-Type': 'application/x-www-form-urlencoded'
                        }
                    }
                );
                downloadLinks.push({
                    filename: unlockResponse.data.filename,
                    download: unlockResponse.data.download,
                    filesize: unlockResponse.data.filesize
                });
            } catch (err) {
                console.error('Failed to unlock link:', err.message);
            }
        }
        
        res.json(downloadLinks);
    } catch (error) {
        console.error('Get links failed:', error.message);
        res.status(500).json({ error: 'Failed to get download links' });
    }
});

// Get TMDB metadata
app.get('/api/metadata/:type/:query', async (req, res) => {
    try {
        const { type, query } = req.params;
        
        const response = await axios.get(`${TMDB_API}/search/${type}`, {
            params: {
                api_key: TMDB_KEY,
                query: query
            }
        });
        
        res.json(response.data.results);
    } catch (error) {
        console.error('TMDB search failed:', error.message);
        res.status(500).json({ error: 'Metadata search failed' });
    }
});

const PORT = process.env.PORT || 3001;
app.listen(PORT, () => {
    console.log(`🎬 Diggz Server running on http://localhost:${PORT}`);
    console.log('Configure Jackett at http://localhost:9117');
    console.log('Get TMDB API key from https://themoviedb.org');
});