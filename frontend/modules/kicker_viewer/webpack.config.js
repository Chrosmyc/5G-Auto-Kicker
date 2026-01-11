import { fileURLToPath } from 'url';
import { dirname, join } from 'path';
import MiniCssExtractPlugin from 'mini-css-extract-plugin';

const __filename = fileURLToPath(import.meta.url)
const __dirname = dirname(__filename)
export default {
    mode: 'development',
    target: 'web',
    entry: './src/KickerViewer.ts',
    output: {
        filename: '[name].bundle.js',
        path: join(__dirname, 'dist'),
        globalObject: 'this',
        library: {
            type: 'module',
        },
    },
    resolve: {
        extensions: ['.ts', '.tsx', '.js', '.html'],
        alias:{
        }
    },
    externals:{
        '../src/KickerViewer': join(__dirname, 'src/KickerViewer.ts')
    },
    module: {
        rules: [
            {
                test: /\.tsx?$/,
                use: 'ts-loader',

            },
            {
                test: /\.html$/,
                use: 'html-loader',

            },
            {
                test: /\.css$/i,
                use: [MiniCssExtractPlugin.loader, 'css-loader']
            },
        ],
    },
    plugins: [
        new MiniCssExtractPlugin(),
    ],
    stats: {
        errorDetails: false,
    },
    experiments: {
        outputModule: true,
    },
};