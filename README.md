# Ten Dates 日本語化プロジェクト

実写の恋愛ゲーム「Ten Dates」（テン・デーツ）を日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。
Steam で販売されている版に対応しています。
前作「Five Dates」の日本語化パッチは [fivedates-ja](https://github.com/higesho/fivedates-ja) にあります。
開発元・販売元とは関係ありません。

- シリーズの作品一覧: https://higesho.github.io/fivedates-series-ja/
- サイト（作品の紹介・入れ方）: https://higesho.github.io/tendates-ja/
- ダウンロード: [リリース](https://github.com/higesho/tendates-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| Ten Dates（2023年） | 公開中 | [TenDates_JP.zip](https://github.com/higesho/tendates-ja/releases/tag/tendates-v1.0) |

入れ方と外し方は、サイトをご覧ください。
パッチは、ゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/` は日本語化 DLL（ゲームのフォルダに置く `version.dll`）のソースです。
Unity（IL2CPP・x64）が `il2cpp_init` を呼んだ直後に、クラスとメソッドを名前で探して組み込み、
画面の文章と字幕をメモリの上で日本語に差し替えます。ゲームの中の位置は固定値で持ちません。

DLL は Visual Studio 2022 の `build.bat` でビルドします（`build.bat test` は確認用の版）。
フックには [MinHook](https://github.com/TsudaKageyu/minhook) を使うので、`src/minhook/` に置いてからビルドしてください。
訳文（`build/text.bin`）とフォント（`build/jp_*.ttf`）は DLL に埋め込みます。リポジトリには入れていません。

`tools/` は文章の抽出、訳の検査と統合、フォントの絞り込み、確認用の操作に使った Python のスクリプトです。
ゲームのフォルダの下の `_jp` に置いて使う想定です。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- Ten Dates の権利は原作の権利者（Wales Interactive ほか）にあります。ゲームの画像・文章の権利は原作の権利者にあります。
- 文字の表示には Noto Sans JP（SIL Open Font License 1.1）を使っています。
- フックには MinHook（BSD 2-Clause License）を使っています。
