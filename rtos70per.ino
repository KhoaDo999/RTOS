#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_Sensor.h>
#include <FreeRTOSConfig.h>
#include "DHT.h"

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo myservo;
#define Dht_pin 32
#define dht_type DHT22
DHT dht(Dht_pin,dht_type);
#define button 26
#define buttonup 14
#define buttondown 27
#define btnmode  12
#define btnexit  13
#define led 4
#define bom 0
#define trigPin 5
#define echoPin  18
#define buzzerPin  25
#define gassensor 35
#define lightsensor 34
#define servoPin  2
#define irsensor  19
#define SOUND_SPEED 0.034
int melody[] = {392, 440, 494, 523}; 

long duration;
float distanceCm;
float humid;
float temp;
bool ledstate;
int gas,light,ir,mode;
int lightthreshold,gasthreshold,highthreshold,lowthreshold,tempthreshold;

SemaphoreHandle_t Sem_Handle;
SemaphoreHandle_t SemHandle;
TimerHandle_t auto_reload_timer = NULL;



void dht22(void* paramaters)
{
  while(1)
  {
  humid= dht.readHumidity();
  temp= dht.readTemperature();
  if(temp>tempthreshold)
  {
  xSemaphoreGive(SemHandle); 
  vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
  vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void stimerlcd() 
{
      auto_reload_timer = xTimerCreate(
                        "timer",        // Name of timer
                        1000 / portTICK_PERIOD_MS,  // Period of timer (in ticks)    //  Setup 1s
                        pdTRUE,                     // Auto-reload
                        (void *)1,                  // Timer ID
                        lcdhienthi);                  // Callback function
    
      xTimerStart(auto_reload_timer, portMAX_DELAY);  
}
void lcdhienthi(TimerHandle_t xTimer)
{
  if( (mode==0) && ((uint32_t)pvTimerGetTimerID(xTimer) == 1) )
  {
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("nhiet do: ");  
    lcd.print(temp);
    lcd.setCursor(0,1);
    lcd.print("do am:");  
    lcd.print(humid);
  }
  else
  {
    lcd.clear();
    if(mode==1)
    {
    lcd.setCursor(0,0);
    lcd.print("nguong anh sang"); 
    lcd.setCursor(7,1); 
    lcd.print(lightthreshold);
    }
    if(mode==2)
    {
    lcd.setCursor(0,0);
    lcd.print("nguong gas"); 
    lcd.setCursor(7,1); 
    lcd.print(gasthreshold);
    }
    if(mode==3)
    {
    lcd.setCursor(0,0);
    lcd.print("nguong nhiet do"); 
    lcd.setCursor(7,1); 
    lcd.print(tempthreshold);
    }
    if(mode==4)
    {
    lcd.setCursor(0,0);
    lcd.print("nguong nuoc thap"); 
    lcd.setCursor(7,1); 
    lcd.print(lowthreshold);
    }
     if(mode==5)
    {
    lcd.setCursor(0,0);
    lcd.print("nguong nuoc cao"); 
    lcd.setCursor(7,1); 
    lcd.print(highthreshold);
    }

    
  }
}

void buttons(void* paramaters)
{
   while(1)
    {
    if (digitalRead(button) == 0)
    {      
      xSemaphoreGive(Sem_Handle); 
      while (digitalRead(button) == 0) 
      {      
        vTaskDelay(50 / portTICK_PERIOD_MS);         //... => Semaphore sẽ không được cấp liên tục
      }
    
      vTaskDelay(50 / portTICK_PERIOD_MS);
    }
  }
}

void cambienanhsang(void* paramaters)
{
  int raw_light;
  bool lightreg,lightnext;
  while(1)
    {
      raw_light = analogRead(lightsensor); // đọc giá trị analog từ cảm biến
      light = map(raw_light, 0, 4096, 100, 0); //cấu hình lại giá trị đã đọc thành từ 0-100
      Serial.print(light);
      vTaskDelay(1000 / portTICK_PERIOD_MS); // delay 1s
  if(light<lightthreshold*10)
    {
      lightnext=true;
    }
  else
    {
      lightnext=false;
    }
  if(lightnext && lightnext!=lightreg ) 
    {     
      ledstate=false;
      xSemaphoreGive(Sem_Handle); 
    }
  if(!lightnext && lightnext!=lightreg ) 
    {
      ledstate=true;
       xSemaphoreGive(Sem_Handle); 
    }
 lightreg=lightnext;
}
}

void battatled(void* paramaters)
{ 
  while(1)
  {
  if (xSemaphoreTake(Sem_Handle, portMAX_DELAY) ) 
  { ledstate=!ledstate;
  if(ledstate)
  digitalWrite(led, HIGH);
  else
  digitalWrite(led, LOW);
  }
}
}


void cambiengas(void* paramaters)
{
  int raw_gas;
  while(1)
    {
      raw_gas = analogRead(gassensor); // đọc giá trị analog từ cảm biến
      gas = map(raw_gas, 0, 4096, 0, 100); //cấu hình lại giá trị đã đọc thành từ 0-100
      if(gas>gasthreshold*10)
        {
        xSemaphoreGive(SemHandle); 
        vTaskDelay(1000 / portTICK_PERIOD_MS); // delay 1s
        }
      vTaskDelay(1000 / portTICK_PERIOD_MS); 
    }
}

void buzzer(void* paramaters)
{
  while(1)
  {
  if(xSemaphoreTake(SemHandle, portMAX_DELAY) )
  {
  Serial.print("buzzer");
  for(int i=0;i<4;i++)
  {
  tone(buzzerPin, melody[i]);
  vTaskDelay(80 / portTICK_PERIOD_MS);
  noTone(buzzerPin); 
  vTaskDelay(80 / portTICK_PERIOD_MS);
  }
  }  
  vTaskDelay(100 / portTICK_PERIOD_MS); 
  }
}

void khoangcach(void* paramaters)
{
  while(1)
{
  digitalWrite(trigPin, LOW);
  vTaskDelay(2 / portTICK_PERIOD_MS);
  digitalWrite(trigPin, HIGH);
  vTaskDelay(10 / portTICK_PERIOD_MS);
  digitalWrite(trigPin, LOW);
  duration = pulseIn(echoPin, HIGH);
  distanceCm = duration * SOUND_SPEED/2; 
}
}

void dkbom(void* paramaters)
{ 
  int bomstate=0;
  while(1)
  {
    if(distanceCm>(lowthreshold*10))
    {
      digitalWrite(bom,HIGH);
      bomstate++;
      vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    if(distanceCm<(highthreshold*10))
    {
      digitalWrite(bom,LOW);
      bomstate=0;
      vTaskDelay(100 / portTICK_PERIOD_MS);
    }
    if(bomstate>=((lowthreshold-highthreshold+5)*60))
    {
      xSemaphoreGive(SemHandle); 
      vTaskDelay(1000 / portTICK_PERIOD_MS); // delay 1s       
    }
      vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

void cambienhongngoai(void* paramaters)
{
while(1)
    {
      ir= digitalRead(irsensor);
      if(ir==0)
        {
        myservo.write(90);
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        }
        else
        {
          myservo.write(0);
        }
      vTaskDelay(100 / portTICK_PERIOD_MS); // delay 1s
    }
}

void setthreshold(void* paramaters)
{ mode=0;
  lightthreshold=5;
  gasthreshold=6;
  highthreshold=5;
  lowthreshold=15;
  tempthreshold=40;
  while(1)
  {
    if(digitalRead(btnmode)==0)
    {
      while(digitalRead(btnmode)==0){}
      if(mode>=5)
      mode=1;
      else
      mode++;
      Serial.print("mode");
      Serial.print(mode);
    }
    if(digitalRead(btnexit)==0)
    {
      while(digitalRead(btnexit)==0){}    
      mode=0;
      Serial.print("mode");
      Serial.print(mode);
    }
    if(digitalRead(buttonup)==0)
    {
      while(digitalRead(buttonup)==0){}
        if(mode==1)
        {
          if(lightthreshold==10)
          lightthreshold=0;
          else
          lightthreshold+=1;
          
        }
        if(mode==2)
        {
          if(gasthreshold==10)
          gasthreshold=0;
          else
          gasthreshold+=1;
           
        }
        if(mode==3)
        {
          if(tempthreshold==50)
          tempthreshold=0;
          else
          tempthreshold+=1;
          
        }
        if(mode==4)
        {
          if(lowthreshold==35)
          lowthreshold=0;
          else
          lowthreshold+=1;
           
        }
        if(mode==5)
        {
          if(highthreshold==35)
          highthreshold=0;
          else
          highthreshold+=1;
          
        }
         vTaskDelay(10 / portTICK_PERIOD_MS);
      }
    
   if(digitalRead(buttondown)==0)
    {
      while(digitalRead(buttondown)==0){}     
        if(mode==1)
        {
          if(lightthreshold==0)
          lightthreshold=10;
          else
          lightthreshold-=1;
        }
        if(mode==2)
        {
           if(gasthreshold==0)
          gasthreshold=10;
          else
          gasthreshold-=1;
        }
         if(mode==3)
        {
           if(tempthreshold==0)
          tempthreshold=50;
          else
          tempthreshold-=1;
        }
        if(mode==4)
        {
           if(lowthreshold==0)
          lowthreshold=35;
          else
          lowthreshold-=1;
        }
        if(mode==5)
        {
           if(highthreshold==0)
          highthreshold=35;
          else
          highthreshold-=1;
        }
         vTaskDelay(10 / portTICK_PERIOD_MS);
      
    } 
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }

}

void setup()
{
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  Serial.begin(115200);
  dht.begin();
  pinMode(trigPin, OUTPUT); 
  pinMode(echoPin, INPUT); 
  pinMode(gassensor, INPUT); 
  pinMode(lightsensor, INPUT); 
  pinMode(irsensor, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(led, OUTPUT);
  pinMode(bom, OUTPUT);
  pinMode(buttonup, INPUT_PULLUP); 
  pinMode(button, INPUT_PULLUP); 
  pinMode(buttondown, INPUT_PULLUP);
  pinMode(btnmode, INPUT_PULLUP);
  pinMode(btnexit, INPUT_PULLUP); 
  noTone(buzzerPin); 
  pinMode(servoPin, OUTPUT);
  myservo.attach(servoPin);
  myservo.write(0);
  Sem_Handle = xSemaphoreCreateBinary(); //cơ chế giúp task giao tiếp 
  SemHandle = xSemaphoreCreateBinary();
  xTaskCreate(dht22, "Sensor", 1024, NULL, 1, NULL); 
  xTaskCreate(khoangcach, "Sensor2", 1024, NULL, 3, NULL); 
  stimerlcd();
  xTaskCreate(buzzer, "Buzzer", 1024, NULL, 2, NULL);
  xTaskCreate(buttons, "SButton", 1024, NULL, 2, NULL);
  xTaskCreate(battatled,"SLed", 1024, NULL, 2, NULL);
  xTaskCreate(dkbom,"dk bom", 1024, NULL, 2, NULL);
  xTaskCreate(cambiengas,"gas sensor", 1024, NULL, 1, NULL);
  xTaskCreate(cambienanhsang,"light sensor", 1024, NULL, 1, NULL);
  xTaskCreate(cambienhongngoai,"ir sensor", 1024, NULL, 1, NULL);
  xTaskCreate(setthreshold,"set nguong", 4096, NULL, 2, NULL);
}

void loop() 
{}