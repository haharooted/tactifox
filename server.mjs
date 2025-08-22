// server.js
import express from 'express';
import fetch from 'node-fetch';
import cors from 'cors'; // Add this import

const app = express();

app.use(express.json());
app.use(cors()); // Add this line to enable CORS for all routes

app.post('/es/:index/_search', async (req, res) => {
  const index = req.params.index;
  const esResponse = await fetch(`http://localhost:9200/${index}/_search`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(req.body)
  });
  const data = await esResponse.json();
  res.json(data);
});

app.listen(9000, () => console.log('Proxy server running on http://localhost:9000'));