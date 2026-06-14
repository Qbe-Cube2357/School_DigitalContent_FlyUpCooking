using UnityEngine;
using UnityEngine.InputSystem;
using System.IO;

public class BalanceFloor : MonoBehaviour
{
    public string filePath = "../MizunoTerm_Game/external/data.txt";
    public float rotationSpeed = 5f;  // 回転の補間速度
    public float positionSpeed = 5f;  // 位置の補間速度
    public float verticalScale = 2f;  // 上下動の強さ

    public float gravity = 1f;        // 弱い重力
    public float liftFactor = 5f;     // 加速度Yが強いときの上昇量
    public float ceilingY = 30f;       // 上限の位置
    public float groundY = 10f;        // 下限の位置
    private float verticalSpeed = 0f; // 仮想速度
    private float verticalPos = 15f;   // 現在位置

    void Start()
    {
        verticalPos = transform.position.y;
    }

    void Update()
    {
        if (!File.Exists(filePath)) return;

        string line = File.ReadAllText(filePath).Trim();
        string[] parts = line.Split(',');

        if (parts.Length >= 6)
        {
            float ax = float.Parse(parts[0]);
            float ay = float.Parse(parts[1]);
            float az = float.Parse(parts[2]);
            float vx = float.Parse(parts[3]);
            float vy = float.Parse(parts[4]);
            float vz = float.Parse(parts[5]);

            // ----------『回転処理』----------
            // 目標回転を作成
            Quaternion targetRot = Quaternion.Euler(ay * 40f, 0f, -ax * 40f);

            // 現在の回転から目標回転へ補間
            transform.rotation = Quaternion.Lerp(transform.rotation, targetRot, rotationSpeed * Time.deltaTime);

            // // ----------『上下処理』----------
            // 弱い重力で下に落ちる
            verticalSpeed -= gravity * Time.deltaTime;

            // 加速度Yが急に高い場合に上昇
            if (ay > 0.2f) // 閾値は調整
            {
                verticalSpeed += vy * liftFactor;
            }

            // 位置を更新
            verticalPos += verticalSpeed * Time.deltaTime;

            // 地面で止める
            if (verticalPos < groundY)
            {
                verticalPos = groundY;
                verticalSpeed = 0f;
            }

            // 上限チェック
            if (verticalPos > ceilingY)
            {
                verticalPos = ceilingY;
                verticalSpeed = 0f;
            }

            // transformに反映
            transform.position = new Vector3(transform.position.x, verticalPos, transform.position.z);
        }
    }

    void LateUpdate()
    {
        if (Keyboard.current != null && Keyboard.current.rKey.wasPressedThisFrame)
        {
            transform.rotation = Quaternion.identity;
            transform.position = Vector3.zero;
            transform.rotation = Quaternion.identity;
            Debug.Log("Rotation Reset.");
        }
    }
}
