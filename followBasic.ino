#define RIGHTA 5
#define RIGHTB 6
#define LEFTA 10
#define LEFTB 9

#define CMD_FORWARD 1
#define CMD_BACKWARD 2
#define CMD_LEFT 3
#define CMD_RIGHT 4
#define CMD_STOP 5

const int RIGHT_FORWARD_SPEED = 155;
const int LEFT_FORWARD_SPEED = 155;
const int RIGHT_BACKWARD_SPEED = 140;
const int LEFT_BACKWARD_SPEED = 155;
const int TURN_SPEED = 140;

const unsigned long COMMAND_TIMEOUT_MS = 500;

char commandBuffer[8];
byte commandLength = 0;
int currentCommand = CMD_STOP;
unsigned long lastCommandMs = 0;
bool movementActive = false;

void setup() {
  pinMode(RIGHTA, OUTPUT);
  pinMode(RIGHTB, OUTPUT);
  pinMode(LEFTA, OUTPUT);
  pinMode(LEFTB, OUTPUT);

  Serial.begin(115200);
  Serial2.begin(115200);

  stopcar();
  lastCommandMs = millis();
  Serial.println("小车启动，等待指令...");
}

void setMotor(int rightA, int rightB, int leftA, int leftB) {
  analogWrite(RIGHTA, rightA);
  analogWrite(RIGHTB, rightB);
  analogWrite(LEFTA, leftA);
  analogWrite(LEFTB, leftB);
}

void forward() {
  setMotor(RIGHT_FORWARD_SPEED, 0, LEFT_FORWARD_SPEED, 0);
  Serial.println("执行: 前进");
}

void backward() {
  setMotor(0, RIGHT_BACKWARD_SPEED, 0, LEFT_BACKWARD_SPEED);
  Serial.println("执行: 后退");
}

void turnright() {
  setMotor(0, 0, TURN_SPEED, 0);
  Serial.println("执行: 右转");
}

void turnleft() {
  setMotor(TURN_SPEED, 0, 0, 0);
  Serial.println("执行: 左转");
}

void stopcar() {
  setMotor(0, 0, 0, 0);
  Serial.println("执行: 停止");
}

void applyCommand(int cmd) {
  if (cmd == currentCommand) {
    return;
  }

  currentCommand = cmd;
  switch (cmd) {
    case CMD_FORWARD:
      forward();
      break;
    case CMD_BACKWARD:
      backward();
      break;
    case CMD_LEFT:
      turnleft();
      break;
    case CMD_RIGHT:
      turnright();
      break;
    case CMD_STOP:
    default:
      stopcar();
      break;
  }
}

void handleCommand(int cmd) {
  if (cmd >= CMD_FORWARD && cmd <= CMD_STOP) {
    lastCommandMs = millis();
    movementActive = (cmd != CMD_STOP);

    if (cmd != currentCommand) {
      Serial.print("收到命令: ");
      Serial.println(cmd);
    }

    applyCommand(cmd);
  } else {
    Serial.println("未知命令，停止");
    movementActive = false;
    applyCommand(CMD_STOP);
  }
}

void resetCommandBuffer() {
  commandLength = 0;
  commandBuffer[0] = '\0';
}

void processCommandLine() {
  if (commandLength == 0) {
    return;
  }

  commandBuffer[commandLength] = '\0';
  int cmd = atoi(commandBuffer);
  resetCommandBuffer();
  handleCommand(cmd);
}

void readMaixCamSerial() {
  while (Serial2.available() > 0) {
    char ch = Serial2.read();

    if (ch == '\r') {
      continue;
    }

    if (ch == '\n') {
      processCommandLine();
      continue;
    }

    if (ch >= '0' && ch <= '9') {
      if (commandLength < sizeof(commandBuffer) - 1) {
        commandBuffer[commandLength++] = ch;
      } else {
        resetCommandBuffer();
      }
    } else {
      resetCommandBuffer();
      Serial.println("串口数据格式错误，已丢弃");
    }
  }
}

void checkCommandTimeout() {
  if (movementActive && millis() - lastCommandMs > COMMAND_TIMEOUT_MS) {
    Serial.println("通信超时，自动停止");
    movementActive = false;
    applyCommand(CMD_STOP);
  }
}

void loop() {
  readMaixCamSerial();
  checkCommandTimeout();
}
