float DIST_VAZIO_CM = 30.0;
float DIST_CHEIO_CM = 8.0;
const float NIVEL_AVISO  = 70.0;
const float NIVEL_ALERTA = 90.0;

float nivelPct = 0;
int estadoNivel = 0;

void calculaNivel(float distancia) {
  nivelPct = (DIST_VAZIO_CM - distancia) / (DIST_VAZIO_CM - DIST_CHEIO_CM) * 100.0;
  nivelPct = constrain(nivelPct, 0.0, 100.0);

  if (nivelPct >= NIVEL_ALERTA)      estadoNivel = 2;
  else if (nivelPct >= NIVEL_AVISO)  estadoNivel = 1;
  else                               estadoNivel = 0;
}
