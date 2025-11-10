#include <Arduino.h>

// --- Definição dos pinos
#define LED1 2 // LED 1
#define BOTAO 18 // Botão que controla o LED 1

// --- Handles das tarefas
TaskHandle_t xHandleLed1 = NULL;
TaskHandle_t xHandleButtonMonitor = NULL;

// Handle da fila
QueueHandle_t fila;


// --- Estado das tarefas (true = ativa, false = suspensa)
volatile bool ledTaskActive[2] = { true, true };

// --- Delay do piscar (em ms)
const TickType_t BLINK_DELAY = pdMS_TO_TICKS(500);

// --- Protótipos
void vTaskPiscaLed(void *pvParameters);
void vTaskButtonMonitor(void *pvParameters);

void setup() 
{
  Serial.begin(115200);
  delay(1000);

  fila = xQueueCreate( 20, sizeof( int ) ); 
  /* Se a fila estiver vazia retorna mensagem de erro */
  if(fila == NULL)
  {
    Serial.println("Erro ao criar a fila");
  } 


  // Configura LEDs
  pinMode(LED1, OUTPUT);
  digitalWrite(LED1, LOW);

  // Configura botões com resistor pull-up interno
  pinMode(BOTAO, INPUT_PULLUP);

  // Parâmetros (endereços fixos dos pinos)
  static int ledPin1 = LED1;

  // Criação das tarefas de LED
  xTaskCreatePinnedToCore(vTaskPiscaLed, "PiscaLED1", 2048, (void *)&ledPin1, 1, &xHandleLed1, 1);

  // Cria tarefa que monitora os botões
  xTaskCreatePinnedToCore(vTaskButtonMonitor, "ButtonMonitor", 4096, NULL, 2, &xHandleButtonMonitor, 0);

  Serial.println("Setup concluído. Tarefas criadas.");
}

void loop() 
{
  // Nada no loop principal — FreeRTOS controla tudo
  vTaskDelay(pdMS_TO_TICKS(1000));
}

//tarefa que lê fila e acende ou apaga o LED
void vTaskPiscaLed(void *pvParameters) 
{
  Serial.print("vTaskPiscaLed Rodando no Core: ");
  Serial.println(xPortGetCoreID());

  int ledPin = *(int *)pvParameters;
  int saidaFila;

  while(true) 
  {
    xQueueReceive(fila, &saidaFila, portMAX_DELAY);
    Serial.print("Lendo da fila: ");
    Serial.println(saidaFila);
    //recebe que botao foi pressioando
    if (saidaFila == 0){
      //led desligado deve ser ligado
      if (digitalRead(ledPin) == 0){
        digitalWrite(ledPin, HIGH);
        vTaskDelay(BLINK_DELAY);
        Serial.println("LED ligado");
      }
      else{
        digitalWrite(ledPin, LOW);
        vTaskDelay(BLINK_DELAY);
        Serial.println("LED desligado");
      }
      
      
    }
  }
}

//tarefa que monitora botao e adiciona na fila
void vTaskButtonMonitor(void *pvParameters) 
{
  (void) pvParameters;

  const unsigned long DEBOUNCE_MS = 50;
  unsigned long lastChangeTime[2] = {0, 0};
  bool lastStableState[2];
  bool lastReading[2];

  // Leitura inicial dos botões
  lastStableState[0] = digitalRead(BOTAO);
  lastReading[0] = lastStableState[0];

  Serial.print("vTaskButton Rodando no Core: ");
  Serial.println(xPortGetCoreID());


  while (true)
  {
    bool r0 = digitalRead(BOTAO);
    unsigned long now = millis();

    if (r0 != lastReading[0]) 
    {
      lastChangeTime[0] = now;
      lastReading[0] = r0;
    }
    else if ((now - lastChangeTime[0]) > DEBOUNCE_MS) 
    {
      if (lastStableState[0] != r0) 
      {
        lastStableState[0] = r0;
        if (r0 == LOW) 
        {
          int low = 0;
          xQueueSendToBack(fila, &low, 100000);
           Serial.println("Botão pressioando");
           Serial.print("Adicionado a fila: ");
           Serial.println(low);
           
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(20)); 
  }
}