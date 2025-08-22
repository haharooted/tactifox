ssh -fN -o ServerAliveInterval=60 -o ServerAliveCountMax=3 -o TCPKeepAlive=yes -L 9200:localhost:9200 -L 5601:localhost:5601 hetziot
