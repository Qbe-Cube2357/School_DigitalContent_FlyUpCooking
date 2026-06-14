// g++ -O3 main.cpp -std=c++11 -framework OpenGL -framework GLUT -I/opt/homebrew/include -L/opt/homebrew/lib -lalut -framework OpenAL -Wno-deprecated
// g++ -O3 main.cpp -std=c++11 -framework OpenGL -framework GLUT `pkg-config --cflags --libs freealut` -framework OpenAL -Wno-deprecated
// g++ -O3 main.cpp -std=c++11 -framework OpenGL -framework GLUT -I/usr/local/include -lalut -framework OpenAL -Wno-deprecated
// g++ -O3 main.cpp -std=c++11 -framework OpenGL -framework GLUT -Wno-deprecated
#include <iostream>
#include <GLUT/glut.h> //OpenGL
#include <math.h>      //数学関数
#include <unistd.h>    //シリアル通信用
#include <fcntl.h>     //シリアル通信用
#include <termios.h>   //シリアル通信用
#include <AL/alut.h>   //OpenAL

// シリアルポート用
// #define DEV_NAME "/dev/cu.usbserial-58971297751" // M5StickC Plus2接続シリアルポート
#define DEV_NAME "/dev/cu.X24024_M5Stick" // M5StickC Plus2接続シリアルポート (Bluetooth)
#define BAUD_RATE 115200                  // 通信速度
#define BUFF_SIZE 4096

// 関数名の宣言
void initGL();
void initAL();
void display();
void reshape(int w, int h);
void keyboard(unsigned char key, int x, int y);
void timer(int value);
void initSerial();
int getSerialData();
void analyzeBuffer();

// グローバル変数
int winW, winH; // ウィンドウサイズ
double fr = 60.0;

// OpenAL
ALuint soundData[2]; // 音源
double sPitch = 1.0; // ピッチ

// シリアル通信関係
int fd;                    // シリアルポート
char bufferAll[BUFF_SIZE]; // 蓄積バッファデータ
int bufferPoint = 0;       // 蓄積バッファデータサイズ
double val[6];             // 受信データ

// メイン関数
int main(int argc, char *argv[])
{
    initSerial(); // シリアルポート初期化

    alutInit(&argc, argv); // OpenAL/ALUT初期化
    initAL();              // OpenAL/ALUT初期設定s

    glutInit(&argc, argv); // OpenGL/GLUTの初期化
    initGL();              // 初期設定
    glutMainLoop();        // イベント待ち無限ループ

    return 0;
}

// ディスプレイコールバック関数
void display()
{
    glClear(GL_COLOR_BUFFER_BIT); // 画面消去

    // 1つの四角形の描画
    glColor3d(1.0, 0.0, fabs(val[5]) / 50.0); // 色（R,G,B，0~1）
    glPushMatrix();
    glTranslated(0.0, 0.0, 0.0);              // 中心座標(px,py,0)
    glRotated(val[5], 0.0, 0.0, 1.0);         // 回転
    glScaled(100.0, val[0] * 100 + 100, 1.0); // サイズ(sx,sy,1)・・・val[0]の値でy方向のサイズが変化
    glutSolidCube(1.0);                       // 四角形
    glPopMatrix();

    glFlush(); // 描画実行（display()関数の一番最後に1回だけ記述）
}

// タイマーコールバック関数
void timer(int value)
{
    glutTimerFunc(1000 / fr, timer, 0); // タイマー再設定・・・timer()関数が1000/fr秒ごとに呼び出される
    glutPostRedisplay();                // ディスプレイイベント強制発生・・・display()関数が呼び出される

    getSerialData(); // 加速度：val[0],val[1],val[2]，角速度val[3], val[4], val[5]を入手
    printf("(%f, %f, %f) (%f, %f, %f)\n", val[0], val[1], val[2], val[3], val[4], val[5]);

    if (fabs(val[0]) > 3.0)
    { // val[0]の絶対値が3より大きい時
        alSourcePlay(soundData[1]);
    }

    alSourcef(soundData[0], AL_PITCH, sPitch + val[5]);
}

// シリアルポートからデータ取得
int getSerialData()
{
    // シリアルポートからの入力用
    char buffer[BUFF_SIZE];
    // buffer[]に受信データ格納
    int len = read(fd, buffer, BUFF_SIZE);

    // bufferAll[]に蓄積
    for (int i = 0; i < len; i++)
    {
        bufferAll[bufferPoint] = buffer[i]; // bufferAll[]にbuffer[]を蓄積
        bufferPoint++;                      // バッファサイズ追加

        if (buffer[i] == '\n')
        {                    // 読み込んだ文字が'\n'(改行)なら受信データの最後
            analyzeBuffer(); // データの解析
            bufferPoint = 0; // bufferAll[]をリセット
        }
    }

    return len;
}

// bufferAll[]分析
void analyzeBuffer()
{
    char inData[6][BUFF_SIZE];
    int dataID = 0; // データ番号
    int j = 0;      // 文字位置

    for (int i = 0; i < bufferPoint; i++)
    {
        inData[dataID][j] = bufferAll[i]; // bufferALl[]の値をinData[][j]に1文字ずつ格納

        if (inData[dataID][j] == ',')
        {                             // カンマ（数値データの区切り）のとき
            inData[dataID][j] = '\0'; // 文字列inData[dataID]完成
            dataID++;                 // 次の数値データ（文字列）に移動
            if (dataID == 6)
                break; // 6を超えないように
            j = 0;     // 次の文字に移動
        }
        else if (inData[dataID][j] == '\n')
        {                             // 改行コード（受信データセットの最後）のとき
            inData[dataID][j] = '\0'; // 文字列生成
            dataID++;                 // 次の数値データに移動
            break;                    // 全データの取得完了
        }
        else
        {        // データの途中
            j++; // 次の文字に移動
        }
    }

    if (dataID == 6)
    { // データが完全に揃っているとき
        // inData[i][]（i=0~5）の文字列を数値化してval[i]に格納
        for (int i = 0; i < 6; i++)
        {
            // 文字列を小数に変換
            val[i] = atof(inData[i]);
        }
    }
}

// 初期化関数
void initGL()
{
    // 描画ウィンドウ生成
    glutInitDisplayMode(GLUT_RGBA); // ディスプレイモードの指定
    glutInitWindowSize(800, 600);   // ウィンドウサイズの指定
    glutCreateWindow("CG");         // ウィンドウの生成

    // コールバック関数の指定
    glutDisplayFunc(display);           // ディスプレイコールバック関数の指定（"display()"）
    glutReshapeFunc(reshape);           // リサイズコールバック関数の指定（"reshape()"）
    glutKeyboardFunc(keyboard);         // キーボードコールバック関数の指定（"keyboard()"）
    glutTimerFunc(1000 / fr, timer, 0); // タイマーコールバック関数（"timer"）

    // 各種設定
    glClearColor(0.0, 0.0, 0.2, 1.0); // ウィンドウクリア色の指定（RGBA）
}

// リシェイプコールバック関数
void reshape(int w, int h)
{
    glViewport(0, 0, w, h); // ウィンドウ内の描画領域(ビューポート)の指定
    // 投影変換の設定
    glMatrixMode(GL_PROJECTION);              // 変換行列の指定（設定対象は投影変換行列）
    glLoadIdentity();                         // 行列初期化
    gluOrtho2D(-w / 2, w / 2, -h / 2, h / 2); // 二次元座標設定（平行投影）
}

// キーボードコールバック関数(key:キーの種類，x,y:座標)
void keyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 27:
        exit(0); // 終了
    default:
        break;
    }
}

// シリアルポート初期化
void initSerial()
{
    struct termios tio;

    // シリアルポートオープン
    fd = open(DEV_NAME, O_RDWR | O_NONBLOCK);
    if (fd < 0)
    { // オープン失敗
        printf("ERROR on device open\n");
        exit(1);
    }
    printf("init serial port\n");

    // 初期設定
    memset(&tio, 0, sizeof(tio));
    tio.c_cflag = CS8 | CLOCAL | CREAD;
    tio.c_cc[VTIME] = 100;
    // ボーレート設定
    cfsetispeed(&tio, BAUD_RATE);
    cfsetospeed(&tio, BAUD_RATE);
    // デバイス設定実施
    tcsetattr(fd, TCSANOW, &tio);
}

// OpenAL初期化処理
void initAL()
{
    ALuint buffer;

    alGenBuffers(1, &buffer); // バッファを用意

    buffer = alutCreateBufferFromFile("sound1.wav"); // ファイルからバッファ生成
    alGenSources(1, &soundData[0]);                  // 音源生成
    alSourcei(soundData[0], AL_BUFFER, buffer);      // 音源にバッファを紐付け（これ以降バッファは不要）
    alSourcei(soundData[0], AL_LOOPING, AL_TRUE);    // ループ再生設定（オン）
    alSourcef(soundData[0], AL_GAIN, 1.0);           // 音量（いつでも変えられる）
    // alSourcef(soundData[0], AL_PITCH, 1.0);          // 音高（いつでも変えられる）
    alSourcef(soundData[0], AL_PITCH, sPitch); // 音高（変数）
    alSourcePlay(soundData[0]);                // 音源再生

    buffer = alutCreateBufferFromFile("sound2.wav"); // ファイルからバッファ生成
    alGenSources(1, &soundData[1]);                  // 音源生成
    alSourcei(soundData[1], AL_BUFFER, buffer);      // 音源にバッファを紐付け（これ以降バッファは不要）
    alSourcei(soundData[1], AL_LOOPING, AL_FALSE);   // ループ再生設定（オフ）
    alSourcef(soundData[1], AL_GAIN, 1.0);           // 音量（いつでも変えられる）
    alSourcef(soundData[1], AL_PITCH, 1.0);          // 音高（いつでも変えられる）
    // alSourcePlay(soundData[1]);  //音源再生
}