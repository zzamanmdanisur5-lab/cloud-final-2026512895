module.exports = async function (context, req) {
    const documents = context.bindings.inputDocuments || [];

    context.res = {
        status: 200,
        headers: {
            "Content-Type": "application/json",
            "Access-Control-Allow-Origin": "*"
        },
        body: documents
    };
};