//Codigo sem o funcionamento do ESP32

var N = 60;
var dn = [];
var dg = [];

// valores iniciais da simulação
var nivelSim = 20;
var gasSim = 5;

// decide o estado conforme o valor (podes ajustar os limites)
function estadoNivel(v) {
  if (v < 60) return 'NORMAL';
  if (v < 85) return 'AVISO';
  return 'ALERTA';
}

function estadoGas(v) {
  if (v < 30) return 'NORMAL';
  if (v < 60) return 'AVISO';
  return 'ALERTA';
}

// gera dados falsos, como se viessem da ESP32
function simula() {
  // o caixote vai enchendo devagar; quando chega a 100% é "esvaziado"
  nivelSim += Math.random() * 2 - 0.3;
  if (nivelSim > 100) nivelSim = 10;
  if (nivelSim < 0) nivelSim = 0;

  // o gás oscila perto de um valor baixo, com picos de vez em quando
  gasSim += Math.random() * 6 - 3;
  if (Math.random() < 0.03) gasSim += 35;
  gasSim = gasSim * 0.95 + 5 * 0.05;
  if (gasSim > 100) gasSim = 100;
  if (gasSim < 0) gasSim = 0;

  var n = Math.round(nivelSim);
  var g = Math.round(gasSim);

  return {
    nivel: n,
    gas: g,
    est_nivel: estadoNivel(n),
    est_gas: estadoGas(g)
  };
}

function pinta(id, estado) {
  var e = document.getElementById(id);

  e.className = 'status ' +
    (estado === 'NORMAL' ? 'normal' :
     estado === 'AVISO' ? 'aviso' : 'alerta');

  e.textContent = estado;
}

function barra(id, valor) {
  var b = document.getElementById(id);
  b.style.width = Math.max(0, Math.min(100, valor)) + '%';
}

function desenha() {
  var c = document.getElementById('graf');
  var x = c.getContext('2d');
  var w = c.width;
  var h = c.height;

  x.clearRect(0, 0, w, h);

  x.font = '15px Arial';
  x.fillStyle = '#78877e';
  x.strokeStyle = '#edf1ee';
  x.lineWidth = 1;

  for (var i = 0; i <= 4; i++) {
    var y = 15 + (h - 35) * i / 4;

    x.beginPath();
    x.moveTo(48, y);
    x.lineTo(w - 10, y);
    x.stroke();

    x.fillText(100 - i * 25, 7, y + 5);
  }

  function linha(d, cor) {
    if (d.length < 2) return;

    x.strokeStyle = cor;
    x.lineWidth = 3;
    x.lineJoin = 'round';
    x.lineCap = 'round';
    x.beginPath();

    for (var i = 0; i < d.length; i++) {
      var px = 48 + (w - 60) * i / (N - 1);
      var py = 15 + (h - 35) * (1 - d[i] / 100);

      if (i === 0) x.moveTo(px, py);
      else x.lineTo(px, py);
    }

    x.stroke();
  }

  linha(dn, '#3278df');
  linha(dg, '#ed963b');
}

function atualiza() {
  var j = simula();

  dn.push(j.nivel);
  dg.push(j.gas);

  if (dn.length > N) {
    dn.shift();
    dg.shift();
  }

  document.getElementById('nivel').textContent = j.nivel;
  document.getElementById('gas').textContent = j.gas;

  pinta('en', j.est_nivel);
  pinta('eg', j.est_gas);

  barra('nivelbar', j.nivel);
  barra('gasbar', j.gas);

  document.getElementById('connection').innerHTML =
    '<span class="dot"></span> Modo simulação';

  document.getElementById('estadoLigacao').textContent =
    'Dados simulados';

  document.getElementById('hora').textContent =
    new Date().toLocaleTimeString('pt-PT');

  desenha();
}

setInterval(atualiza, 1000);
atualiza();
