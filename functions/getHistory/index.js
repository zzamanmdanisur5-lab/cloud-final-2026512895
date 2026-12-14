module.exports = async function (context, req) {
    let docs = context.bindings.historyDocs || [];
    const from = req.query.from ? new Date(req.query.from).getTime() : 0;
    const to = req.query.to ? new Date(req.query.to).getTime() : Date.now();

    const filtered = docs.filter(d => {
        const t = new Date(d.timestamp).getTime();
        return t >= from && t <= to;
    });

    context.res = {
        status: 200,
        headers: { "Content-Type": "application/json", "Access-Control-Allow-Origin": "*" },
        body: filtered
    };
};