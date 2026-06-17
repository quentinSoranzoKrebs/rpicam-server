const ws = require('ws')
const https = require('https');
const fs = require('fs');

const server = https.createServer({
  cert: fs.readFileSync('/etc/letsencrypt/live/devsk.org/cert.pem'),
  key: fs.readFileSync('/etc/letsencrypt/live/devsk.org/privkey.pem')
});

const serv = new ws.WebSocketServer({ server })
server.listen(8081);

serv.on('connection', function connection(ws) {
    console.log('connected client')
    senderConnection = ws
    ws.on('error', console.error)
  
    ws.on('message', function message(d) {
      const data = JSON.parse(d);
      if (data.offer || data.answer || data.candidate) {
        for (const cl of serv.clients) {
          if (cl === ws) continue
          cl.send(JSON.stringify(data))
        }
      }
      console.log('received:', data)
    })
});
