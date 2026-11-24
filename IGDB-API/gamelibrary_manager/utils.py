async def api_fetch_json(query: str, endpoint: str = ""):
    """Make an IGDB API request/query to the specified endpoint
    and return the decoded response as json.

    Request to /games endpoint by default if no endpoint arg given"""
    from .asgi import IGDBsession

    # The data to send in the body of the request
    # can be a FormData object or anything that can be passed into FormData,
    # e.g. bytes, a dictionary, or file-like object.
    data = bytes(query, 'utf-8')

    if endpoint:
        endpoint = "/v4/"+endpoint
    
    async with IGDBsession.request("POST", endpoint, data=data) as response:
        return await response.json()
    
