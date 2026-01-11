import cors from 'cors'
import express from 'express'
import fs from 'fs'
import path, { dirname } from 'path'
import { fileURLToPath } from 'url'

const __filename = fileURLToPath(import.meta.url);
const __dirname = dirname(__filename);

const URDF_FOLDER = '../../../../urdf_model/Kicker_URDF/'

const app = express()
const port = 3000


app.use(cors({
    origin: '*',
    optionsSuccessStatus: 200
}))

app.use('/model', express.static(path.join(__dirname, URDF_FOLDER)))

app.get('/', (_, res) => { res.send('hello') })

const bold = (str) => `\x1b[1m${str}\x1b[0m`
const green = (str) => `\x1b[32m${str}\x1b[0m`
const cyan = (str) => `\x1b[36m${str}\x1b[0m`

app.listen(port, () => {
    console.clear()

    console.log(
        `${bold(green(`Express Backend`))} running on
➜  Url: ${cyan(`http://localhost:${port}`)}`
    );
});