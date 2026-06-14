#include "M5StickCPlus2.h"  //M5StickC Plus2用のライブラリ
#include "BluetoothSerial.h" //Bluetooth用のライブラリ

BluetoothSerial SerialBT; //Bluetooth用

// 1月20日

//最初に1回だけ実行
void setup()
{
  //M5StickCP2の初期化
  auto cfg = M5.config();
  StickCP2.begin(cfg);

  //ディスプレイ関係の設定（省略可能）
  StickCP2.Display.setRotation(1);  //画面表示方向
  StickCP2.Display.setTextColor(GREEN);  //文字色
  StickCP2.Display.setTextDatum(middle_center);  //文字原点位置
  StickCP2.Display.setFont(&fonts::FreeSansBold9pt7b);  //フォント

  //シリアル通信の初期設定（通信速度115200bps）
  Serial.begin(115200);

  //Bluetooth開始
  SerialBT.begin("X24024_M5Stick");
}

//連続的に実行
void loop()
{
  //IMU（加速度＆角速度）の更新確認
  auto imu_update = StickCP2.Imu.update();

  //IMUの更新があったとき
  if (imu_update) {
     auto data = StickCP2.Imu.getImuData();

    //加速度＆角速度
    float accX = data.accel.x, accY = data.accel.y, accZ = data.accel.z;
    float gyrX = data.gyro.x, gyrY = data.gyro.y, gyrZ = data.gyro.z;

    //ディスプレイ表示
    StickCP2.Display.clear();  //画面消去
    StickCP2.Display.setCursor(0, 40);
    StickCP2.Display.printf("IMU:\n");
    StickCP2.Display.printf("%0.2f %0.2f %0.2f\n", accX, accY, accZ);  //加速度
    StickCP2.Display.printf("%0.2f %0.2f %0.2f\n", gyrX, gyrY, gyrZ);  //角速度

    //シリアル通信
    Serial.printf("%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n", accX, accY, accZ, gyrX, gyrY, gyrZ);

    //シリアル通信　(Bluetooth経由)
    SerialBT.printf("%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n", accX, accY, accZ, gyrX, gyrY, gyrZ);
  }
  
  delay(10);  //一時停止
}
