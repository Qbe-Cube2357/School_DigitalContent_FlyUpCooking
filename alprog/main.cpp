// Homebrewでfreealutをインストール，たぶん一番上のコンパイルコマンドで通るはず
// g++ -O3 main.cpp -framework OpenGL -framework GLUT -I/opt/homebrew/include -L/opt/homebrew/lib -lalut -framework OpenAL -Wno-deprecated
// g++ -O3 main.cpp -framework OpenGL -framework GLUT `pkg-config --cflags --libs freealut` -framework OpenAL -Wno-deprecated
// g++ -O3 main.cpp -framework OpenGL -framework GLUT -I/usr/local/include -lalut -framework OpenAL -Wno-deprecated
#include <iostream>
#include <math.h>
#include <GLUT/glut.h> //OpenGL
#include <AL/alut.h>   //OpenAL

// 関数名の宣言
void display();
void reshape(int w, int h);
void timer(int value);
void keyboard(unsigned char key, int x, int y);
void initGL();
void initAL();

// グローバル変数
int winW, winH;
double fr = 30.0;

// OpenAL
ALuint soundData[2]; // 音源

// メイン関数
int main(int argc, char *argv[])
{
    alutInit(&argc, argv); // OpenAL/ALUT初期化
    initAL();              // OpenAL/ALUT初期設定

    glutInit(&argc, argv); // OpenGL/GLUT初期化
    initGL();              // OpenGL/GLUT初期設定

    glutMainLoop(); // イベント待ち無限ループ突入

    return 0;
}

//--------------------------------表示--------------------------------
void display()
{
    // 画面消去
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 行列初期化
    glLoadIdentity();

    glColor3d(1.0, 0.0, 0.0);
    glPushMatrix();
    glTranslated(0.0, 0.0, 0.0);
    glScaled(50.0, 50.0, 1.0);
    glutSolidCube(1.0);
    glPopMatrix();

    // 後処理
    glutSwapBuffers();
}

// リシェイプコールバック関数
void reshape(int w, int h)
{
    winW = w;
    winH = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-winW / 2, winW / 2, -winH / 2, winH / 2, -500, 500);
    glMatrixMode(GL_MODELVIEW);
}

// タイマーコールバック関数
void timer(int value)
{
    glutPostRedisplay();                // ディスプレイイベント強制発生
    glutTimerFunc(1000 / fr, timer, 0); // タイマー再設定
}

// キーボードコールバック関数(key:キーの種類，x,y:座標)
void keyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 27:
        exit(0);

    default:
        break;
    }
}

// OpenGL初期化処理
void initGL()
{
    // 描画ウィンドウ生成
    glutInitWindowSize(800, 600);                              // ウィンドウサイズ指定
    glutInitDisplayMode(GLUT_RGBA | GLUT_DEPTH | GLUT_DOUBLE); // ディスプレイモード設定
    glutCreateWindow("CG");                                    // ウィンドウ生成

    // コールバック関数
    glutDisplayFunc(display);           // ディスプレイ
    glutReshapeFunc(reshape);           // リサイズ
    glutKeyboardFunc(keyboard);         // キーボード
    glutTimerFunc(1000 / fr, timer, 0); // タイマー

    // 各種設定
    glClearColor(0.1, 0.1, 0.3, 1.0);
    glEnable(GL_DEPTH_TEST);
}

// OpenAL初期化処理
void initAL()
{
    ALuint buffer;

    alGenBuffers(1, &buffer); // バッファを用意

    buffer = alutCreateBufferFromFile("./sound1.wav"); // ファイルからバッファ生成
    alGenSources(1, &soundData[0]);                    // 音源生成
    alSourcei(soundData[0], AL_BUFFER, buffer);        // 音源にバッファを紐付け（これ以降バッファは不要）
    alSourcei(soundData[0], AL_LOOPING, AL_TRUE);      // ループ再生設定（オン）
    alSourcef(soundData[0], AL_GAIN, 1.0);             // 音量（いつでも変えられる）
    alSourcef(soundData[0], AL_PITCH, 1.0);            // 音高（いつでも変えられる）
    alSourcePlay(soundData[0]);                        // 音源再生

    buffer = alutCreateBufferFromFile("./sound2.wav"); // ファイルからバッファ生成
    alGenSources(1, &soundData[1]);                    // 音源生成
    alSourcei(soundData[1], AL_BUFFER, buffer);        // 音源にバッファを紐付け（これ以降バッファは不要）
    alSourcei(soundData[1], AL_LOOPING, AL_FALSE);     // ループ再生設定（オフ）
    alSourcef(soundData[1], AL_GAIN, 1.0);             // 音量（いつでも変えられる）
    alSourcef(soundData[1], AL_PITCH, 1.0);            // 音高（いつでも変えられる）
    // alSourcePlay(soundData[1]);  //音源再生
}
