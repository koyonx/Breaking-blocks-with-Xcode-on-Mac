#include <Siv3D.hpp>

// ゲームの状態を定義
enum class GameState
{
    Title,       // タイトル画面
    Playing,     // ゲームプレイ中
    GameOver,    // ゲームオーバー
    GameClear    // ゲームクリア
};

// ブロックの情報を保持する構造体
struct Block
{
    Rect rect;
    bool isAlive;

    Block(const Rect& r) : rect(r), isAlive(true) {}

    void draw() const
    {
        if (isAlive)
        {
            rect.draw(Palette::Blue);
            // ブロックに枠線を描画して見やすくする
            rect.drawFrame(1, 0, Palette::White);
        }
    }
};

void Main()
{
    // 画面設定
    Window::Resize(800, 600);
    
    // フォントの準備 (40ピクセル、太字のゴシック体)
    const Font font(40, Typeface::Bold);

    // 効果音の準備
    // シンプルな「ドン」という音（ゲーム開始時のSiv3Dの標準音）を効果音として使用
    const AudioAsset soundHit(U"hit");
    const AudioAsset soundBreak(U"break");
    const AudioAsset soundMiss(U"miss");

    // ゲーム変数
    GameState state = GameState::Title; // 初期状態はタイトル
    int score = 0;
    int blocksLeft = 0; // 残りブロック数
    
    // --- ゲームオブジェクト ---
    RectF paddle(Arg::center(400, 550), 80, 10);
    Circle ball(400, 400, 8);
    Vec2 ballVelocity = Vec2(400, -400); // 速度ベクトル (pixels/sec)
    
    Array<Block> blocks;

    // --- ゲーム初期化関数 ---
    auto initGame = [&]()
    {
        state = GameState::Playing;
        score = 0;
        
        // パドルとボールの位置リセット
        paddle.setCenter(400, 550);
        ball.setPos(400, 400);
        
        // ランダムな方向でボール発射（速度は一定）
        double angle = Random(20_deg, 160_deg); // 20度から160度の間でランダム
        ballVelocity = Vec2(Cos(angle), Sin(angle)) * 400;
        
        // ブロック再配置
        blocks.clear();
        const int numRows = 5;
        const int numCols = 10;
        const int blockWidth = 60;
        const int blockHeight = 20;
        const int startX = 100;
        const int startY = 50;
        const int spacing = 5;

        for (int r = 0; r < numRows; ++r)
        {
            for (int c = 0; c < numCols; ++c)
            {
                Rect blockRect(startX + c * (blockWidth + spacing),
                               startY + r * (blockHeight + spacing),
                               blockWidth,
                               blockHeight);
                blocks.emplace_back(blockRect);
            }
        }
        blocksLeft = blocks.size();
    };

    // --- メインループ ---
    while (System::Update())
    {
        const double deltaTime = Scene::DeltaTime();

        // ------------------------------------
        // A. 状態ごとの描画と処理
        // ------------------------------------
        
        if (state == GameState::Title)
        {
            font(U"ブロック崩し").drawAt(Scene::Center().movedBy(0, -50), Palette::White);
            font(U"クリックでスタート").drawAt(Scene::Center().movedBy(0, 50), Palette::Yellow);
            
            if (MouseL.down())
            {
                initGame(); // ゲーム開始
            }
        }
        else if (state == GameState::GameOver)
        {
            font(U"ゲームオーバー！").drawAt(Scene::Center().movedBy(0, -50), Palette::Red);
            font(U"スコア: {}", score).drawAt(Scene::Center().movedBy(0, 50), Palette::White);
            font(U"クリックでリトライ").drawAt(Scene::Center().movedBy(0, 150), Palette::Yellow);
            
            if (MouseL.down())
            {
                initGame();
            }
        }
        else if (state == GameState::GameClear)
        {
            font(U"ゲームクリア！").drawAt(Scene::Center().movedBy(0, -50), Palette::Green);
            font(U"スコア: {}", score).drawAt(Scene::Center().movedBy(0, 50), Palette::White);
            font(U"クリックでタイトルへ").drawAt(Scene::Center().movedBy(0, 150), Palette::Yellow);
            
            if (MouseL.down())
            {
                state = GameState::Title;
            }
        }
        else if (state == GameState::Playing)
        {
            // --- B. パドルの操作 ---
            paddle.x = Cursor::Pos().x - paddle.w / 2;
            paddle.x = Clamp(paddle.x, 0.0, Scene::Width() - paddle.w);// 画面内にパドルを制限

            // --- C. ボールの移動 ---
            ball.moveBy(ballVelocity * deltaTime);

            // --- D. 衝突判定とゲームロジック ---

            // 1. 画面の壁との衝突
            if ((ball.x < ball.r && ballVelocity.x < 0) || (ball.x > Scene::Width() - ball.r && ballVelocity.x > 0))
            {
                ballVelocity.x *= -1;
                soundHit.playOneShot();
            }
            if (ball.y < ball.r && ballVelocity.y < 0)
            {
                ballVelocity.y *= -1;
                soundHit.playOneShot();
            }
            // 下の壁に落ちたらゲームオーバー
            else if (ball.y > Scene::Height() + ball.r)
            {
                soundMiss.playOneShot();
                state = GameState::GameOver;
            }

            // 2. パドルとの衝突
            if (ballVelocity.y > 0 && paddle.intersects(ball))
            {
                // ボールをパドルの上辺に戻す
                ball.y = paddle.y - ball.r;
                ballVelocity.y *= -1;
                
                // パドル中央からの距離に応じてX方向の速度を調整
                double centerDiff = ball.x - paddle.center().x;
                ballVelocity.x += centerDiff * 7;
                ballVelocity = ballVelocity.setLength(450.0); // 衝突後、少し速くする
                
                soundHit.playOneShot();
            }

            // 3. ブロックとの衝突
            int currentBlocksLeft = blocksLeft;
            for (auto& block : blocks)
            {
                if (block.isAlive && block.rect.intersects(ball))
                {
                    // 衝突した瞬間
                    block.isAlive = false;
                    score += 100; // スコア加算
                    blocksLeft--;
                    soundBreak.playOneShot();
                    
                    // 単純な反射（Y軸反転）
                    ballVelocity.y *= -1;
                    
                    // ブロックは1つずつ消えるので、ループを抜ける
                    break;
                }
            }

            // 4. ゲームクリア判定
            if (blocksLeft == 0)
            {
                state = GameState::GameClear;
            }

            // --- E. 描画 ---
            
            // ブロックを描画
            for (const auto& block : blocks)
            {
                block.draw();
            }
            
            // パドルとボールを描画
            paddle.draw(Palette::Brown);
            ball.draw(Palette::Red);

            // スコア表示
            font(U"SCORE: {}", score).draw(10, 10, Palette::Yellow);
        }
    }
}
