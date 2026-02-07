const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Smart Waste Dashboard</title>
  <style>
    body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; text-align: center; margin: 0; padding: 0; background-color: #1a1a1a; color: #fff; }
    h1 { color: #4CAF50; margin-top: 20px; }
    .container { display: flex; flex-direction: column; align-items: center; justify-content: center; }
    .img-container { position: relative; width: 320px; height: 240px; margin: 20px; border: 4px solid #4CAF50; border-radius: 8px; overflow: hidden; background: #000; }
    img { width: 100%; height: 100%; object-fit: cover; }
    .stats-container { display: flex; gap: 20px; margin-top: 20px; flex-wrap: wrap; justify-content: center; }
    .card { background: #333; padding: 20px; border-radius: 10px; width: 120px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
    .card h3 { margin: 0; font-size: 1.2rem; color: #ccc; }
    .card p { margin: 10px 0 0; font-size: 2rem; font-weight: bold; }
    .plastic { color: #e67e22; }
    .paper { color: #3498db; }
    .metal { color: #95a5a6; }
    .detected-info { margin: 20px; font-size: 1.5rem; background: #222; padding: 15px; border-radius: 8px; border: 1px solid #444; width: 80%; max-width: 400px; }
    .status-text { color: #4CAF50; font-weight: bold; }
  </style>
</head>
<body>
  <h1>Smart Waste Sorter</h1>
  
  <div class="container">
    <div class="img-container">
      <div style="display:flex;align-items:center;justify-content:center;height:100%;color:#4CAF50;">
        <h2>System Active</h2>
      </div>
    </div>

    <div class="detected-info">
      Last Detected: <span id="last-detected" class="status-text">None</span>
    </div>

    <div class="stats-container">
      <div class="card">
        <h3>Plastic</h3>
        <p id="count-plastic" class="plastic">0</p>
      </div>
      <div class="card">
        <h3>Paper</h3>
        <p id="count-paper" class="paper">0</p>
      </div>
      <div class="card">
        <h3>Metal</h3>
        <p id="count-metal" class="metal">0</p>
      </div>
    </div>
  </div>

  <script>
    setInterval(function() {
      fetch('/stats')
        .then(response => response.json())
        .then(data => {
          document.getElementById('last-detected').innerText = data.last_label + " (" + (data.confidence * 100).toFixed(1) + "%)";
          document.getElementById('count-plastic').innerText = data.plastic;
          document.getElementById('count-paper').innerText = data.paper;
          document.getElementById('count-metal').innerText = data.metal;
        })
        .catch(error => console.log('Error fetching stats:', error));
    }, 1000);

  </script>
</body>
</html>
)rawliteral";
