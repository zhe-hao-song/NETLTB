(function () {
    'use strict';

    document.getElementById('js-test').className = 'success';
    document.getElementById('css-test').className = 'success';

    function getOutput() {
        return document.getElementById('output');
    }

    async function testGet() {
        var out = getOutput();
        out.textContent = '>>> 发送 GET 请求到 /api/data.json ...\n';
        try {
            var resp = await fetch('/api/data.json');
            var data = await resp.json();
            out.textContent += '<<< 响应: ' + resp.status + ' ' + resp.statusText + '\n';
            out.textContent += '<<< 内容类型: ' + resp.headers.get('Content-Type') + '\n\n';
            out.textContent += JSON.stringify(data, null, 2);
        } catch (e) {
            out.textContent += '<<< 错误: ' + e.message;
        }
    }

    async function testHead() {
        var out = getOutput();
        out.textContent = '>>> 发送 HEAD 请求到 /index.html ...\n';
        try {
            var resp = await fetch('/index.html', { method: 'HEAD' });
            out.textContent += '<<< 响应: ' + resp.status + ' ' + resp.statusText + '\n';
            resp.headers.forEach(function (v, k) {
                out.textContent += '<<< ' + k + ': ' + v + '\n';
            });
        } catch (e) {
            out.textContent += '<<< 错误: ' + e.message;
        }
    }

    async function test404() {
        var out = getOutput();
        out.textContent = '>>> 发送 GET 请求到 /not-exist.html ...\n';
        try {
            var resp = await fetch('/not-exist.html');
            out.textContent += '<<< 响应: ' + resp.status + ' ' + resp.statusText + '\n';
            var text = await resp.text();
            out.textContent += '<<< Body: ' + text.substring(0, 100);
        } catch (e) {
            out.textContent += '<<< 错误: ' + e.message;
        }
    }

    window.testGet = testGet;
    window.testHead = testHead;
    window.test404 = test404;
})();
